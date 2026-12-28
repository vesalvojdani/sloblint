module ID = IntDomain.IntDomTuple
module FD = FloatDomain.FloatDomTupleImpl

module IndexDomain = (* TODO: hide type t = ID.t, require explicit (un)lift *)
struct
  include IntDomain.IntDomWithDefaultIkind (ID) (IntDomain.PtrDiffIkind) (* TODO: add ptrdiff cast into to_int? *)
  let lift x = ID.cast_to ~kind:Internal (Cilfacade.ptrdiff_ikind ()) x (* TODO: proper castkind *)
  let unlift x = x
end

module SizeDomain:
sig
  include IntDomain.ZDefault (* hide type t = ID.t, require explicit (un)lift *)
  val lift: ID.t -> t
  val unlift: t -> ID.t

  val of_index: IndexDomain.t -> t
  (** Convert an index to size, {e assuming} it is non-negative.

      This is useful for comparing an index with a size.
      A negative index check must be done separately, if needed.
      This conversion is more precise than size to index, which may overflow. *)
end =
struct
  include IntDomain.IntDomWithDefaultIkind (ID) (struct let ikind () = !GoblintCil.kindOfSizeOf end) (* TODO: add ptrdiff cast into to_int? *)
  let lift x = ID.cast_to ~kind:Internal !GoblintCil.kindOfSizeOf x (* TODO: proper castkind *)
  let unlift x = x

  let of_index index =
    let index_nonneg = IndexDomain.meet index (IndexDomain.starting Z.zero) in (* exclude negative indices *)
    lift (IndexDomain.unlift index_nonneg) (* cast in lift should never underflow *)
end

module Offs = Offset.MakeLattice (IndexDomain)

(** Pointer arithmetic on offsets.

    What an index in an offset counts depends on the object that it is applied to:
    - elements, if the object is an array;
    - objects of the same type, if the object is not an array and is not itself the target of an index:
      pointer arithmetic treats such an object as an array of one element (C11 6.5.6p7), and an allocated block is an array of objects of the type that it was given;
    - bytes, if the object is not an array and is the target of an index.

    So [a[2][1]] is byte 1 of element 2 of an array [a] of integers, and [s[0][5]] is byte 5 of a struct [s].
    A byte index stands for a position inside the object, also if widening has made it larger than the object.
    {!Offs.to_index} converts offsets of this form to bytes. *)
module PointerArith =
struct
  (** The size of an object of type [t] in bytes, or [None] if it is unknown or zero. *)
  let size_of t =
    match Cilfacade.bytesSizeOf t with
    | size when size > 0 -> Some (Z.of_int size)
    | _ -> None
    | exception GoblintCil.SizeOfError _ -> None

  let elem_typ t = match GoblintCil.unrollType t with
    | TArray (et, _, _) -> Some et
    | _ -> None

  (** The number of elements of an array of type [t], if it has a constant length that is not zero. *)
  let array_length t = match GoblintCil.unrollType t with
    | TArray (_, len, _) ->
      begin match GoblintCil.lenOfArray len with
        | 0 -> None
        | len -> Some (Z.of_int len)
        | exception GoblintCil.LenOfArray -> None
      end
    | _ -> None

  (** Whether an object of type [t] ends in an array without a constant length (flexible array member), which extends to the end of the block. *)
  let rec has_open_end t = match GoblintCil.unrollType t with
    | TArray _ -> array_length t = None
    | TComp ({cstruct = true; cfields = (_ :: _) as cfields; _}, _) -> has_open_end (BatList.last cfields).ftype
    | _ -> false

  let type_sig = GoblintCil.typeSigWithAttrs (List.filter (fun (GoblintCil.Attr (name, _)) -> name <> "arraylen"))
  let same_typ t1 t2 = CilType.Typsig.equal (type_sig t1) (type_sig t2)

  let rec contains_vla t = match GoblintCil.unrollType t with
    | TArray (_, Some len, _) when not (GoblintCil.isConstant len) -> true
    | TArray (t, _, _) -> contains_vla t
    | _ -> false

  let zero () = IndexDomain.of_int Z.zero
  let is_zero i = IndexDomain.equal_to Z.zero i = `Eq
  let is_definite i = IndexDomain.to_int i <> None

  (** A set of positions in bytes: those from [lo] to [hi] that are [rem] modulo [step]. *)
  type positions = {lo: Z.t; hi: Z.t; step: Z.t; rem: Z.t}

  let index_range () = IntDomain.Size.range (Cilfacade.ptrdiff_ikind ())
  let min_index () = fst (index_range ())
  let max_index () = snd (index_range ())

  let bounds i =
    let default d = function Some x -> x | None -> d () in
    (default min_index (IndexDomain.minimal i), default max_index (IndexDomain.maximal i))

  (** The index of all values from [lo] to [hi]. *)
  let of_bounds (lo, hi) =
    if Z.equal lo hi && Z.leq (min_index ()) lo && Z.leq hi (max_index ()) then
      IndexDomain.of_int lo
    else if Z.leq lo (min_index ()) || Z.geq hi (max_index ()) then
      IndexDomain.top ()
    else
      IndexDomain.of_interval (lo, hi)

  let start = {lo = Z.zero; hi = Z.zero; step = Z.one; rem = Z.zero}
  let everywhere () = {lo = min_index (); hi = max_index (); step = Z.one; rem = Z.zero}
  let is_start p = Z.equal p.lo Z.zero && Z.equal p.hi Z.zero
  let shift b p = {p with lo = Z.add p.lo b; hi = Z.add p.hi b; rem = Z.erem (Z.add p.rem b) p.step}

  (** The positions in an object of [size] bytes, if there are any, and the ones outside of it.
      [width] bytes from the position have to be in the object. *)
  let partition ~width size p =
    let last = match size with
      | Some size -> Z.sub size (Z.max width Z.one)
      | None -> Z.max p.hi Z.zero (* an array without constant length *)
    in
    let some p = if Z.leq p.lo p.hi then Some p else None in
    let outside =
      if Z.geq p.lo Z.zero then {p with lo = Z.max p.lo (Z.succ last)}
      else if Z.leq p.hi last then {p with hi = Z.min p.hi Z.minus_one}
      else p
    in
    (some {p with lo = Z.max p.lo Z.zero; hi = Z.min p.hi last}, some outside)

  (** Split the positions into the number of whole objects of [size] bytes before them and the positions inside the object. *)
  let split size p =
    let k_lo = Z.fdiv p.lo size and k_hi = Z.fdiv p.hi size in
    let inside =
      if Z.equal k_lo k_hi then
        shift (Z.neg (Z.mul k_lo size)) p
      else
        let step = Z.gcd p.step size in
        let rem = Z.erem p.rem step in
        {lo = rem; hi = Z.add (Z.sub size step) rem; step; rem}
    in
    (of_bounds (k_lo, k_hi), inside)

  (** Any byte in an object of type [t] that is the target of an index. *)
  let rec any_byte t: Offs.t =
    `Index (IndexDomain.top (), Option.fold ~none:`NoOffset ~some:any_byte (elem_typ t))

  (** The offsets of the positions [p] in an object of type [t]: that of the object itself, if this is a possible position, and that of bytes in it.
      [indexed] is whether the object is the target of an index.
      If [width] is not zero, the offsets are those of an access to [width] bytes: a byte in a struct, or in the elements that the access may touch, if it does not stay in one. *)
  let rec inside ~width ~indexed t p: Offs.t list =
    if is_start p && Z.equal width Z.zero then
      [`NoOffset]
    else
      match elem_typ t with
      | Some et ->
        begin match size_of et with
          | Some size ->
            let k, p' = split size p in
            if Z.gt width Z.zero && Z.gt (Z.add p'.hi width) size then
              [`Index (of_bounds (Z.fdiv p.lo size, Z.fdiv (Z.add p.hi (Z.pred width)) size), any_byte et)]
            else
              List.map (fun o -> `Index (k, o)) (inside ~width ~indexed:true et p')
          | None -> List.map (fun o -> `Index (IndexDomain.top (), o)) (anywhere et)
        end
      | None when Z.gt width Z.zero && Cilfacade.isStructOrUnionType t ->
        let o = `Index (of_bounds (p.lo, p.hi), `NoOffset) in
        [if indexed then o else `Index (zero (), o)]
      | None ->
        let byte p: Offs.t =
          let o = `Index (of_bounds (p.lo, p.hi), `NoOffset) in
          if indexed then o else `Index (zero (), o)
        in
        if Z.leq p.lo Z.zero && Z.equal p.rem Z.zero then
          `NoOffset :: (if Z.leq p.step p.hi then [byte {p with lo = p.step}] else [])
        else
          [byte p]

  (** The offsets of all positions in an object of type [t] that is the target of an index. *)
  and anywhere t: Offs.t list =
    match elem_typ t, size_of t with
    | Some et, _ -> List.map (fun o -> `Index (IndexDomain.top (), o)) (anywhere et)
    | None, Some size -> inside ~width:Z.zero ~indexed:true t {(everywhere ()) with lo = Z.zero; hi = Z.pred size}
    | None, None -> [`Index (IndexDomain.top (), `NoOffset)]

  (** [add ~target t o n] moves a pointer to offset [o] in a variable of type [t] by [n] objects of type [target].
      [multiple] is a number that divides [n]; the index domain may know others.

      A pointer to an element of an array may only be moved in this array (C11 6.5.6p8), and a pointer to an object in bytes only in this object (C11 6.3.2.3p7).
      But programs get from a member of a struct to the struct and to its other members in this way, so there are two cases:
      - A pointer to an array or to one of its elements is taken to stay in the array if this is possible.
      - Otherwise the pointer may leave the object that it points to. The result has the possible positions in this object and those in the enclosing object,
        which are computed from the layout of the types, as [offsetof] and [sizeof] are.

      The type of a field's struct is taken from the field, since objects may be stored in an array of another type.

      If [width] is not zero, the offsets are those of an access to [width] bytes from there, see {!access}. *)
  let add ?(width=Z.zero) ?(multiple=Z.one) ~(target: GoblintCil.typ option) (t: GoblintCil.typ) (o: Offs.t) (n: IndexDomain.t): Offs.t list =
    (* Binary operations on offsets should not generate overflow warnings in SV-COMP *)
    let@ () = GobRef.wrap AnalysisState.executing_speculative_computations true in
    let target_size = Option.bind target size_of in
    let step = (* the difference in bytes *)
      match target_size with
      | Some size ->
        let lo, hi = bounds n in
        {lo = Z.mul lo size; hi = Z.mul hi size; step = Z.mul size multiple; rem = Z.zero}
      | None when is_zero n -> start
      | None -> everywhere ()
    in
    (* [n] as a number of objects of type [et], if this is always a whole number *)
    let whole_elems et =
      match target, target_size, size_of et with
      | Some target, Some target_size, Some size when Z.divisible target_size size && GoblintCil.isScalarType target && Cilfacade.isStructOrUnionType et ->
        None (* a pointer to a member of [et] *)
      | _, Some target_size, Some size when Z.divisible target_size size ->
        Some (if Z.equal target_size size then n else IndexDomain.mul n (IndexDomain.of_int (Z.divexact target_size size)))
      | _, Some target_size, Some size when Z.divisible size target_size -> (* e.g. in [(char * ) a + i * size] *)
        let per_elem = Z.divexact size target_size in
        if Z.divisible multiple per_elem || is_zero (IndexDomain.rem n (IndexDomain.of_int per_elem)) then
          Some (IndexDomain.div n (IndexDomain.of_int per_elem))
        else
          None
      | Some target, None, _ | Some target, _, None ->
        let same_elems = match elem_typ target, elem_typ et with
          | Some target_et, Some et_et -> same_typ target_et et_et
          | _, _ -> false
        in
        if contains_vla target || contains_vla et then (
          if same_typ target et || same_elems then (
            Assumptions.add "Pointer arithmetic assumes arrays of the same element type, one of variable length, to have the same length";
            Some n
          )
          else
            None
        )
        else if same_typ target et then
          Some n
        else
          None
      | _, _, _ -> None
    in
    let bounds_in t i = (* an index that is not known is in the bounds of the array *)
      let lo, hi = bounds i in
      match array_length t with
      | Some len when not (Z.equal lo hi) && Z.leq lo len && Z.geq hi Z.zero -> (Z.max lo Z.zero, Z.min hi len)
      | _ -> (lo, hi)
    in
    (* The elements that are [k] elements after [i], if they must be outside of an array of type [t]. A pointer may also point to the end of an array. *)
    let outside_array t i k =
      let i_lo, i_hi = bounds_in t i and k_lo, k_hi = bounds k in
      let lo = Z.add i_lo k_lo and hi = Z.add i_hi k_hi in
      if Z.lt hi Z.zero || GobOption.exists (Z.gt lo) (array_length t) then Some (lo, hi) else None
    in
    let in_elements size (lo, hi) p = (* positions [p] in the elements from [lo] to [hi] *)
      if Z.equal lo hi then
        shift (Z.mul lo size) p
      else
        let step = Z.gcd size p.step in
        {lo = Z.add (Z.mul lo size) p.lo; hi = Z.add (Z.mul hi size) p.hi; step; rem = Z.erem p.rem step}
    in
    let is_member (f: GoblintCil.fieldinfo) t = match GoblintCil.unrollType t with
      | TComp (c, _) -> CilType.Compinfo.equal c f.fcomp
      | _ -> false
    in
    let is_last (f: GoblintCil.fieldinfo) =
      not f.fcomp.cstruct || CilType.Fieldinfo.equal f (BatList.last f.fcomp.cfields)
    in
    let position_of ?typ o = (* the bytes from the start of an object to an offset in it, or in an object of another type *)
      let lo, hi = bounds (Offs.to_index ?typ o) in
      {lo; hi; step = Z.one; rem = Z.zero}
    in
    (* The possible offsets in the object of type [t], and the possible positions outside of it, relative to its start.
       [outermost] is whether the object is the whole variable, which is not left.
       [at_end] is whether it ends where the variable ends, so that an array without a constant length may have elements. *)
    let rec go ~outermost ~at_end ~indexed t (o: Offs.t): Offs.t list * positions option =
      match o with
      | `NoOffset ->
        begin match elem_typ t, size_of t with
          | Some et, size when Z.equal width Z.zero && not (outermost && Z.equal step.lo step.hi) ->
            let stays = match size with
              | Some size -> Z.lt step.lo size && Z.geq step.hi Z.zero && GobOption.for_all (Z.gt size) target_size
              | None -> Z.geq step.hi Z.zero
            in
            if stays then
              (match whole_elems et with Some k when not (is_start step) -> [`Index (k, `NoOffset)] | _ -> inside ~width ~indexed t step), None
            else
              place ~outermost ~at_end ~indexed t step
          | _, _ -> place ~outermost ~at_end ~indexed t step
        end
      | `Index (i, o') when elem_typ t <> None || outermost && not indexed ->
        let is_array = elem_typ t <> None in
        let et = Option.value (elem_typ t) ~default:t in
        let is_open = not is_array && has_open_end t in (* There is no other object of the type after this one. *)
        let move k p = (* to positions [p] in the elements that are [k] after [i] *)
          match size_of et, outside_array t i k with
          | Some size, Some elems when not outermost -> ([], Some (in_elements size elems p))
          | _, _ ->
            let i' = IndexDomain.add i k in
            (List.map (fun o -> `Index (i', o)) (inside ~width ~indexed:true et p), None)
        in
        let is_outside = match bounds i, array_length t with
          | (lo, hi), Some len -> Z.lt hi Z.zero || Z.geq lo len
          | (_, hi), None -> is_array && (Z.lt hi Z.zero || not at_end)
        in
        begin match o', whole_elems et with
          | _, _ when Z.gt width Z.zero && is_outside && not outermost -> (* an access behind the end of an array in a struct *)
            ([], Some (position_of ~typ:t o))
          | `NoOffset, Some k when not is_open ->
            begin match move k start, size_of et with
              | (stay, None), Some size when not outermost && GobOption.exists (Z.gt size) target_size && not (is_definite i && is_definite k) ->
                (* A pointer to a smaller type, as in [(char * ) &s->a[i] - offsetof(struct s, a)], does not have to stay in this array. *)
                let i_lo, i_hi = bounds_in t i and k_lo, k_hi = bounds k in
                (stay, snd (partition ~width (size_of t) (in_elements size (Z.add i_lo k_lo, Z.add i_hi k_hi) start)))
              | r, _ -> r
            end
          | _, _ ->
            let stay, leave = match o' with
              | `Field _ when Z.gt width Z.zero && is_array && not (Cilfacade.isStructOrUnionType et) -> (* a struct in an array of scalars *)
                place ~outermost:false ~at_end:false ~indexed:true et (position_of o')
              | _ -> go ~outermost:false ~at_end:(at_end && array_length t = None) ~indexed:true et o'
            in
            let stay = List.map (fun o -> `Index (i, o)) stay in
            begin match leave, size_of et with
              | None, _ -> (stay, None)
              | Some _, Some _ when Z.gt width Z.zero && not is_array && not (Cilfacade.isStructOrUnionType t) ->
                ([`Index (i, `NoOffset)], None) (* The type of a block may not be known. *)
              | Some p, Some size ->
                (* The pointer has left an object that is not an array, or the access is wider than an element, so it does not have to stay in this array. *)
                let elems = match bounds_in t i, array_length t with
                  | (lo, hi), Some len when Z.gt width Z.zero && Z.equal hi len && not (is_definite i) -> (* The whole access is taken to stay in the array. *)
                    (lo, Z.max lo (Z.fdiv (Z.sub (Z.mul len size) (Z.add p.hi width)) size))
                  | elems, _ -> elems
                in
                let q = in_elements size elems p in
                if Z.gt width Z.zero || is_open then
                  let stay', leave' = place ~outermost ~at_end ~indexed t q in
                  (stay @ stay', leave')
                else
                  let k, p' = split size p in
                  let inside, outside = if outermost then (Some q, None) else partition ~width (size_of t) q in
                  ((if inside = None then stay else stay @ fst (move k p')), outside)
              | Some p, None ->
                (stay @ List.map (fun o -> `Index (IndexDomain.top (), o)) (anywhere et), if outermost then None else Some (everywhere ()))
            end
        end
      | `Index (i, o') when not indexed -> (* The object is a member and not an array, so only byte indices in it are possible positions in it. *)
        let stay, leave = go ~outermost:false ~at_end ~indexed:true t o' in
        if is_zero i then
          let stay = List.map (function `NoOffset -> `NoOffset | o -> `Index (i, o)) stay in
          match leave with
          | None -> (stay, None)
          | Some p ->
            let stay', leave' = place ~outermost ~at_end ~indexed t p in
            (stay @ stay', leave')
        else
          place ~outermost ~at_end ~indexed t (everywhere ())
      | `Index (b, o') -> (* a byte index *)
        let from_byte p =
          let lo, hi = bounds b in
          let lo = Z.max lo Z.zero in
          let hi = match size_of t with Some size when not (has_open_end t) -> Z.min hi (Z.pred size) | _ -> hi in
          if Z.equal lo hi then
            shift lo p
          else
            {lo = Z.add lo p.lo; hi = Z.add hi p.hi; step = Z.one; rem = Z.zero}
        in
        begin match o' with
          | `NoOffset -> place ~outermost ~at_end ~indexed t (from_byte step)
          | _ when Z.gt width Z.zero -> place ~outermost ~at_end ~indexed t (from_byte (position_of o'))
          | _ ->
            let stay, leave = go ~outermost:false ~at_end:false ~indexed:true GoblintCil.voidType o' in
            let stay = List.map (fun o -> `Index (b, o)) stay in
            match leave with
            | None -> (stay, None)
            | Some p ->
              let stay', leave' = place ~outermost ~at_end ~indexed t (from_byte p) in
              (stay @ stay', leave')
        end
      | `Field (f, _) when Z.gt width Z.zero && not (is_member f t) && (Cilfacade.isStructOrUnionType t || not indexed && not outermost) -> (* a member of another type than the one that is there *)
        place ~outermost ~at_end ~indexed t (position_of o)
      | `Field (f, o') ->
        let stay, leave = go ~outermost:false ~at_end:(at_end && is_last f) ~indexed:false f.ftype o' in
        let stay = List.map (fun o -> `Field (f, o)) stay in
        match leave with
        | None -> (stay, None)
        | Some p ->
          let p = match Cilfacade.fieldBitsOffsetOnly f with
            | b -> shift (Z.of_int (b / 8)) p
            | exception GoblintCil.SizeOfError _ -> everywhere ()
          in
          let stay', leave' =
            if is_member f t || outermost then
              place ~outermost ~at_end ~indexed t p
            else if is_start p && Z.equal width Z.zero then
              ([`NoOffset], None)
            else
              ([], Some p)
          in
          (stay @ stay', leave')
    and place ~outermost ~at_end ~indexed t p =
      match size_of t with
      | _ when is_start p && Z.equal width Z.zero -> ([`NoOffset], None)
      | Some size ->
        begin match partition ~width (Some size) p with
          | Some p, None -> (inside ~width ~indexed t p, None)
          | _, _ when outermost && elem_typ t <> None -> (inside ~width ~indexed t p, None)
          | _, _ when outermost && Z.gt width Z.zero && not (Cilfacade.isStructOrUnionType t) -> ([`NoOffset], None)
          | _, _ when outermost && has_open_end t && Z.geq p.hi Z.zero -> (inside ~width ~indexed t {p with lo = Z.max p.lo Z.zero}, None)
          | _, _ when outermost -> (* also an object after or before the variable, or another one in the same block *)
            let k, p' = split size p in
            if Z.gt width Z.zero && Z.gt (Z.add p'.hi width) size then
              ([`Index (IndexDomain.top (), any_byte t)], None)
            else
              (List.map (fun o -> `Index (k, o)) (inside ~width ~indexed:true t p'), None)
          | stay, leave -> (Option.fold ~none:[] ~some:(inside ~width ~indexed t) stay, leave)
        end
      | None when elem_typ t <> None && (outermost || at_end && Z.geq p.lo Z.zero) -> (inside ~width ~indexed t p, None) (* no constant length *)
      | None when outermost -> (List.map (fun o -> `Index (IndexDomain.top (), o)) (anywhere t), None)
      | None -> ([], Some p)
    in
    fst (go ~outermost:true ~at_end:true ~indexed:false t o)

  (** The offset in a block of objects of type [into] of index [i] in the same block of objects of type [from]. *)
  let convert ~(from: GoblintCil.typ) ~(into: GoblintCil.typ) i: Offs.t =
    let@ () = GobRef.wrap AnalysisState.executing_speculative_computations true in
    match size_of from, size_of into with
    | Some from_size, Some into_size when Z.divisible from_size into_size ->
      `Index (IndexDomain.mul i (IndexDomain.of_int (Z.divexact from_size into_size)), `NoOffset)
    | Some from_size, Some into_size ->
      let lo, hi = bounds i in
      let k, p = split into_size {lo = Z.mul lo from_size; hi = Z.mul hi from_size; step = from_size; rem = Z.zero} in
      begin match inside ~width:Z.zero ~indexed:true into p with
        | [o] -> `Index (k, o)
        | _ when elem_typ into = None -> `Index (k, `Index (of_bounds (p.lo, p.hi), `NoOffset))
        | _ -> `Index (IndexDomain.top (), `Index (IndexDomain.top (), `NoOffset))
      end
    | _, _ -> `Index (IndexDomain.top (), `NoOffset)

  (** The type of the object at an offset, or [Offset.Type_of_error] if it leads to a byte in an object.
      A field gives the type of the steps after it, also if it is not a member of the type before it.
      This is the case for private data that is stored in an array member of another type. *)
  let type_of ~base (o: Offs.t) =
    let rec type_of ~indexed ~base (o: Offs.t) =
      match o, GoblintCil.unrollType base with
      | `Field (f, o), _ -> type_of ~indexed:false ~base:f.ftype o
      | `Index (_, o), TArray (t, _, _) -> type_of ~indexed:true ~base:t o
      | `Index (_, o), (TComp _ as t) when not indexed -> type_of ~indexed:true ~base:t o
      | _, _ -> Offs.type_of ~base o
    in
    type_of ~indexed:false ~base o

  (** Whether a pointer to an object of type [t] may point to an object of type [found]. *)
  let fits t found =
    match size_of t, size_of found with
    | Some size, Some found_size when Z.equal size found_size ->
      begin match GoblintCil.unrollType t, GoblintCil.unrollType found with
        | (TInt _ | TEnum _ | TPtr _), (TInt _ | TEnum _ | TPtr _) -> true
        | _, _ -> same_typ t found
      end
    | _, _ -> false

  (** The offset in an object of type [t] of the sub-object at byte [b] to which a pointer to [target] can point (see {!fits}), if there is one.
      Elements of arrays are considered only if [arrays] is set. *)
  let rec sub_object ~arrays ~target t b: Offs.t option =
    if Z.equal b Z.zero && fits target t then
      Some `NoOffset
    else
      match GoblintCil.unrollType t with
      | TComp ({cstruct = true; cfields; _}, _) ->
        List.find_map (fun (f: GoblintCil.fieldinfo) ->
            match f.fbitfield, size_of f.ftype with
            | None, f_size when f_size <> None || elem_typ f.ftype <> None ->
              let b = Z.sub b (Z.of_int (Cilfacade.fieldBytesOffsetOnly f)) in
              if Z.leq Z.zero b && GobOption.for_all (Z.lt b) f_size then
                Option.map (fun o -> `Field (f, o)) (sub_object ~arrays ~target f.ftype b)
              else
                None
            | _, _ -> None
            | exception GoblintCil.SizeOfError _ -> None
          ) cfields
      | TArray (et, _, _) when arrays ->
        Option.bind (size_of et) (fun size ->
            Option.map (fun o -> `Index (IndexDomain.of_int (Z.fdiv b size), o)) (sub_object ~arrays ~target et (Z.erem b size))
          )
      | _ -> None

  (** Replace a byte index at the end of offset [o] in an object of type [t] by the sub-object at this byte to which a pointer to [target] can point,
      if the byte is definite and there is such a sub-object (see {!sub_object}). *)
  let resolve ~arrays ~target t (o: Offs.t): Offs.t option =
    let rec go ~indexed t (o: Offs.t): Offs.t option =
      match o, elem_typ t with
      | `NoOffset, _ -> None
      | `Field (f, o'), _ -> Option.map (fun o' -> `Field (f, o')) (go ~indexed:false f.ftype o')
      | `Index (i, `Index (b, `NoOffset)), None when not indexed && is_zero i ->
        Option.bind (IndexDomain.to_int b) (sub_object ~arrays ~target t)
      | `Index (i, o'), Some et -> Option.map (fun o' -> `Index (i, o')) (go ~indexed:true et o')
      | `Index (i, o'), None when not indexed -> Option.map (fun o' -> `Index (i, o')) (go ~indexed:true t o')
      | `Index (b, `NoOffset), None -> Option.bind (IndexDomain.to_int b) (sub_object ~arrays ~target t)
      | `Index _, None -> None
    in
    go ~indexed:false t o

  (** The offsets at which an object of type [target] is accessed through a pointer to offset [o] in a variable of type [t].
      A scalar is accessed at the object of its type that is there, if there is one.
      This is also done if [o] leads to a member of another struct type than the one that is there.
      Otherwise it is accessed at a byte index of the smallest struct or union that contains all bytes of the scalar, or in elements of an array at an unknown byte index,
      so that not only the object at the start is taken to be accessed, and not the whole of a larger object.
      [copy] is whether this is also done for a struct, if there is an object of another type. *)
  let access ?(copy=false) ~target t (o: Offs.t): Offs.t list =
    let rec is_bitfield: Offs.t -> bool = function
      | `NoOffset -> false
      | `Field (f, `NoOffset) -> f.fbitfield <> None
      | `Field (_, o) | `Index (_, o) -> is_bitfield o
    in
    let resolve o' = if is_bitfield o then o' else Option.value (resolve ~arrays:true ~target t o') ~default:o' in
    let is_there o = match type_of ~base:t o with
      | t -> same_typ t target
      | exception Offset.Type_of_error _ -> false
    in
    match size_of target with
    | Some width when GoblintCil.isScalarType target -> List.map resolve (add ~width ~target:None t o (zero ()))
    | Some width when copy && not (GoblintCil.isScalarType t || GoblintCil.isVoidType t || is_there (resolve o)) -> (* The type of a block may not be known. *)
      add ~width ~target:None t o (zero ())
    | _ -> [resolve o]
end

module Mval = Mval.MakeLattice (Offs)
module AD = AddressDomain.AddressSet (Mval) (ID)
module Addr =
struct
  include AD.Addr
  module Offs = Offs
  module Mval = Mval
end
