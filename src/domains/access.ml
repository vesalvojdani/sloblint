(** Memory accesses and their manipulation. *)

open GoblintCil
open Pretty
open GobConfig

module M = Messages
module PointerArith = PreValueDomain.PointerArith

(* Some helper functions to avoid flagging race warnings on atomic types, and
 * other irrelevant stuff, such as mutexes and functions. *)

let is_ignorable_comp_name = function
  | "__pthread_mutex_s" | "__pthread_rwlock_arch_t" | "__jmp_buf_tag" | "_pthread_cleanup_buffer" | "__pthread_cleanup_frame" | "__cancel_jmp_buf_tag" | "_IO_FILE" -> true
  | cname when String.starts_with ~prefix:"__anon" cname ->
    begin match Cilfacade.split_anoncomp_name cname with
      | (true, Some ("__once_flag" | "__pthread_unwind_buf_t" | "__cancel_jmp_buf"), _) -> true (* anonstruct *)
      | (false, Some ("pthread_mutexattr_t" | "pthread_condattr_t" | "pthread_barrierattr_t"), _) -> true (* anonunion *)
      | _ -> false
    end
  | "lock_class_key" -> true (* kernel? *)
  | _ -> false

let is_ignorable_attrs attrs =
  let is_ignorable_attr = function
    | Attr ("volatile", _) when not (get_bool "ana.race.volatile") -> true (* volatile & races on volatiles should not be reported *)
    | Attr ("atomic", _) -> true (* C11 _Atomic *)
    | _ -> false
  in
  List.exists is_ignorable_attr attrs

let rec is_ignorable_type (t: typ): bool =
  (* efficient pattern matching first *)
  match t with
  | TNamed ({ tname = "atomic_t" | "pthread_mutex_t" | "pthread_once_t" | "pthread_rwlock_t" | "pthread_spinlock_t" | "spinlock_t" | "pthread_cond_t" | "atomic_flag" | "FILE" | "__FILE"; _ }, _) -> true
  | TComp ({ cname; _}, _) when is_ignorable_comp_name cname -> true
  | TInt (IInt, attr) when hasAttribute "mutex" attr -> true (* kernel? *)
  | TFun _ -> true
  | _ ->
    if is_ignorable_attrs (typeAttrsOuter t) then (* only outer because we unroll TNamed ourselves *)
      true
    else (
      (* unroll TNamed once *)
      (* can't use unrollType because we want to check TNamed-s at all intermediate typedefs as well *)
      match t with
      | TNamed ({ttype; _}, attrs) -> is_ignorable_type (typeAddAttributes attrs ttype)
      | _ -> false
    )

let rec is_ignorable_type_offset (t: typ) (o: _ Offset.t): bool =
  (* similar to Cilfacade.typeOffset but we want to check types at all intermediate offsets as well *)
  if is_ignorable_type t then
    true (* type at offset so far ignorable, no need to recurse *)
  else (
    match o with
    | `NoOffset -> false (* already checked t *)
    | `Index (_, o') ->
      begin match unrollType t with
        | TArray (et, _, attrs) ->
          let t' = Cilfacade.typeBlendAttributes attrs et in
          is_ignorable_type_offset t' o'
        | _ -> false (* index on non-array *)
      end
    | `Field (f, o') ->
      begin match unrollType t with
        | TComp (_, attrs) ->
          let t' = Cilfacade.typeBlendAttributes attrs f.ftype in
          is_ignorable_type_offset t' o'
        | _ -> false (* field on non-compound *)
      end
  )

(** {!is_ignorable_type} for {!typsig}. *)
let is_ignorable_typsig (ts: typsig): bool =
  (* efficient pattern matching first *)
  match ts with
  | TSComp (_, cname, _) when is_ignorable_comp_name cname -> true
  | TSFun _ -> true
  | TSBase t -> is_ignorable_type t
  | _ -> is_ignorable_attrs (typeSigAttrs ts)

(** {!is_ignorable_type_offset} for {!typsig}. *)
let rec is_ignorable_typsig_offset (ts: typsig) (o: _ Offset.t): bool =
  if is_ignorable_typsig ts then
    true (* type at offset so far ignorable, no need to recurse *)
  else (
    match o with
    | `NoOffset -> false (* already checked t *)
    | `Index (_, o') ->
      begin match ts with
        | TSArray (ets, _, attrs) ->
          let ts' = Cilfacade.typeSigBlendAttributes attrs ets in
          is_ignorable_typsig_offset ts' o'
        | _ -> false (* index on non-array *)
      end
    | `Field (f, o') ->
      begin match ts with
        | TSComp (_, _, attrs) ->
          let t' = Cilfacade.typeBlendAttributes attrs f.ftype in
          is_ignorable_type_offset t' o' (* switch to type because it is more precise with TNamed *)
        | _ -> false (* field on non-compound *)
      end
  )

let is_ignorable_mval = function
  | ({vaddrof = false; vattr; _}, _) when hasAttribute "thread" vattr -> true (* Thread-Local Storage *)
  | (v, o) -> is_ignorable_type_offset v.vtype o (* can't use Cilfacade.typeOffset because we want to check types at all intermediate offsets as well *)

let is_ignorable_memo = function
  | (`Type ts, o) -> is_ignorable_typsig_offset ts o
  | (`Var v, o) -> is_ignorable_mval (v, o)

(** Type signature for memory locations by type.
    An object may also be accessed through a qualified version of its type, at the type of the other signedness, and an enum at its integer type (C11 6.5p7),
    so these are one type. The attributes that make a type ignorable are kept. *)
let type_sig (t: typ): typsig =
  let rec go t =
    match unrollType t with
    | TInt (ik, a) -> TInt (signedVersionOf ik, a)
    | TEnum (ei, a) -> TInt (signedVersionOf ei.ekind, a)
    | TArray (et, len, a) -> TArray (go et, len, a)
    | t -> t
  in
  typeSigWithAttrs (List.filter (fun a -> is_ignorable_attrs [a] || hasAttribute "mutex" [a])) (go t)

(** Whether an lvalue of this type may access any object. *)
let is_byte_typsig = function
  | TSBase (TVoid _ | TInt ((IChar | ISChar | IUChar), _)) -> true
  | _ -> false

module TSH = Hashtbl.Make (CilType.Typsig)

(** Whether an object of type [t] contains one of the given type at some offset, or is one. *)
let contained_types (t: typ): typsig -> bool =
  let types = TSH.create 10 in
  let rec visit t =
    let ts = type_sig t in
    if not (TSH.mem types ts) then (
      TSH.replace types ts ();
      match unrollType t with
      | TArray (et, _, _) -> visit et
      | TComp (c, _) -> List.iter (fun f -> visit f.ftype) c.cfields
      | _ -> ()
    )
  in
  visit t;
  TSH.mem types

let typeVar  = TSH.create 101
let typeIncl = TSH.create 101
let collect_direct_arithmetic = ref false

let init (f:file) =
  collect_direct_arithmetic := get_bool "ana.race.direct-arithmetic";
  let visited_vars = Hashtbl.create 100 in
  let add tsh t v =
    let rec add' ts o =
      TSH.add tsh ts (v, o);
      (* Account for aliasing to any level of array.
         See 06-symbeq/50-type_array_via_ptr_rc.c. *)
      match ts with
      | TSArray (ts', _, _) -> add' ts' (`Index ((), o))
      | _ -> ()
    in
    if not (is_ignorable_type t) then
      add' (type_sig t) `NoOffset
  in
  let visit_field fi =
    (* TODO: is_ignorable_type? *)
    (* TODO: Direct ignoring doesn't really work since it doesn't account for pthread inner structs/unions being only reachable via ignorable types. *)
    add typeIncl fi.ftype fi
  in
  let visit_glob = function
    | GCompTag (c,_) ->
      if not (is_ignorable_type (TComp (c, []))) then
        List.iter visit_field c.cfields
    | GVarDecl (v,_) | GVar (v,_,_) ->
      if not (Hashtbl.mem visited_vars v.vid) then begin
        (* TODO: is_ignorable? *)
        add typeVar v.vtype v;
        (* ignore (printf "init adding %s : %a" v.vname d_typsig ((typeSig v.vtype))); *)
        Hashtbl.replace visited_vars v.vid true
      end
    | GFun (f, _) -> (* only locals that a pointer may reach *)
      List.iter (fun v -> if v.vaddrof then add typeVar v.vtype v) (f.sformals @ f.slocals)
    | _ -> ()
  in
  List.iter visit_glob f.globals

let reset () =
  TSH.clear typeVar;
  TSH.clear typeIncl

type acc_typ = [ `Type of CilType.Typ.t | `Struct of CilType.Compinfo.t * Offset.Unit.t ] [@@deriving eq, ord, hash]
(** Old access type inferred from an expression. *)

module MemoRoot =
struct
  include Printable.StdLeaf
  type t = [`Var of CilType.Varinfo.t | `Type of CilType.Typsig.t] [@@deriving eq, ord, hash]

  let name () = "memoroot"

  let pretty () vt =
    (* Imitate old printing for now *)
    match vt with
    | `Var v -> CilType.Varinfo.pretty () v
    | `Type (TSComp (_, name, _)) -> Pretty.dprintf "(struct %s)" name
    | `Type t -> Pretty.dprintf "(%a)" Cilfacade.pretty_typsig_like_typ t

  include Printable.SimplePretty (
    struct
      type nonrec t = t
      let pretty = pretty
    end
    )
end

(** Memory location of an access. *)
module Memo =
struct
  include Printable.StdLeaf
  type t = MemoRoot.t * Offset.Unit.t [@@deriving eq, ord, hash]

  let name () = "memo"

  let pretty () (vt, o) =
    (* Imitate old printing for now *)
    match vt with
    | `Var v -> Pretty.dprintf "%a%a" CilType.Varinfo.pretty v Offset.Unit.pretty o
    | `Type (TSComp (_, name, _)) -> Pretty.dprintf "(struct %s)%a" name Offset.Unit.pretty o
    | `Type t -> Pretty.dprintf "(%a)%a" Cilfacade.pretty_typsig_like_typ t Offset.Unit.pretty o

  include Printable.SimplePretty (
    struct
      type nonrec t = t
      let pretty = pretty
    end
    )

  let of_ty (ty: acc_typ): t =
    match ty with
    | `Struct (c, o) -> (`Type (TSComp (c.cstruct, c.cname, [])), o)
    | `Type t -> (`Type (type_sig t), `NoOffset)

  let to_mval: t -> Mval.Unit.t option = function
    | (`Var v, o) -> Some (v, o)
    | (`Type _, _) -> None

  let add_offset ((vt, o): t) o2: t = (vt, Offset.Unit.add_offset o o2)
end

(** Whether [c] is the structure of the type [atomic_t] in Linux. *)
let is_atomic_t (c: compinfo) =
  String.starts_with ~prefix:"__anon" c.cname &&
  match Cilfacade.split_anoncomp_name c.cname with
  | (true, Some "atomic_t", _) -> true
  | _ -> false

(** Whether the start of array [lval], moved by [i] objects of the type that [t] points to, may be in this array. *)
let stays_in_array op lval i t =
  let size t = Option.value (PointerArith.size_of t) ~default:Z.one in
  match Cil.getInteger (Cil.constFold true i), Cil.unrollType t with
  | Some i, TPtr (target, _) ->
    let bytes = Z.mul (if op = MinusPI then Z.neg i else i) (size target) in
    let array = PointerArith.size_of (Cilfacade.typeOfLval lval) in (* none for a flexible array member *)
    Z.geq bytes Z.zero && GobOption.for_all (Z.lt bytes) array
  | _, _ -> op <> MinusPI

(* TODO: What is the logic for get_type? *)
let rec get_type (fb: typ Lazy.t) : exp -> acc_typ = function
  | AddrOf (h,o) | StartOf (h,o) ->
    let rec f htyp =
      match htyp with
      | TComp (ci,_) -> `Struct (ci, Offset.Unit.of_cil o)
      | TNamed (ti,_) -> f ti.ttype
      | _ -> `Type (Lazy.force fb) (* TODO: Why fb not htyp? *)
    in
    begin match o with
      | Field (f, on) -> `Struct (f.fcomp, Offset.Unit.of_cil o)
      | NoOffset | Index _ ->
        begin match h with
          | Var v -> f (v.vtype)
          | Mem e ->
            begin match get_type fb e with
              | `Struct (c, o') when not (is_atomic_t c) (* accessed by [atomic_read] in this way *) ->
                `Struct (c, Offset.Unit.add_offset o' (Offset.Unit.of_cil o)) (* field below casts, e.g. [*(volatile int * )&p->f] *)
              | _ -> f (Lazy.force fb) (* TODO: type of Mem doesn't have to be the fallback type if offsets present? *)
            end
        end
    end
  | SizeOf _ | SizeOfE _ | SizeOfStr _ | AlignOf _ | AlignOfE _ | AddrOfLabel _  ->
    `Type (uintType) (* TODO: Correct types from typeOf? *)
  | UnOp (_,_,t) -> `Type t
  | BinOp ((PlusPI | IndexPI | MinusPI) as op, e, i, t) ->
    (* As in PointerArith, a pointer to an element of an array field is taken to stay in the array, except by a constant that leads out of it,
       or if it is moved back as a pointer to another type, as in [container_of]. Other arithmetic may leave the field. *)
    let e' = Cil.stripCasts e in
    begin match e', get_type fb e' with
      | StartOf lval, `Struct (c, o) when stays_in_array op lval i t -> `Struct (c, Offset.Unit.add_offset o (`Index ((), `NoOffset)))
      | BinOp _, (`Struct _ as s) when op <> MinusPI || e == e' -> s
      | _, _ -> `Type t
    end
  | BinOp (_,_,_,t) -> `Type t
  | CastE (_,t,e) ->
    begin match get_type fb e with
      | `Struct s -> `Struct s
      | _         -> `Type t
    end
  | Question (_,b,c,t) ->
    begin match get_type fb b, get_type fb c with
      | `Struct (s1,o1), `Struct (s2,o2)
        when CilType.Compinfo.equal s1 s2 && Offset.Unit.equal o1 o2 ->
        `Struct (s1, o1)
      | _ -> `Type t
    end
  | Const _
  | Lval _
  | Real _
  | Imag _ ->
    `Type (Lazy.force fb) (* TODO: is this right? *)

let get_type fb e =
  (* printf "e = %a\n" d_plainexp e; *)
  let r = get_type fb e in
  (* printf "result = %a\n" d_acct r; *)
  match r with
  | `Type t as x ->
    begin match Cil.unrollType t with
      | TPtr (t, a) ->  `Type t (* Why this special case? Almost always taken if not `Struct. *)
      | _ -> x
    end
  | x -> x (* Mostly for `Struct, but also rare cases with non-pointer `Type. Should they happen at all? *)

let get_val_type e: acc_typ =
  let fb = lazy (
    try Cilfacade.typeOf e
    with Cilfacade.TypeOfError _ -> voidType (* Why is this a suitable default? *)
  )
  in
  get_type fb e


(** Add access to {!Memo} after distributing. *)
let add_one ~side memo: unit =
  let ignorable = is_ignorable_memo memo in
  if M.tracing then M.trace "access" "add_one %a (ignorable = %B)" Memo.pretty memo ignorable;
  if not ignorable then
    side memo

(** Distribute empty access set for type-based access to variables and containing fields.
    Empty access sets are needed for prefix-type_suffix race checking. *)
let rec add_distribute_outer ~side ~side_empty (ts: typsig) (o: Offset.Unit.t) =
  let memo = (`Type ts, o) in
  if M.tracing then M.tracei "access" "add_distribute_outer %a" Memo.pretty memo;
  add_one ~side memo; (* Add actual access for non-recursive call, or empty access for recursive call when side is side_empty. *)

  (* distribute to variables of the type *)
  let vars = TSH.find_all typeVar ts in
  List.iter (fun (v, o') ->
      (* same offset, but on variable or its elements *)
      add_one ~side:side_empty (`Var v, Offset.Unit.add_offset o' o) (* Switch to side_empty. *)
    ) vars;

  (* recursively distribute to fields containing the type *)
  let fields = TSH.find_all typeIncl ts in
  List.iter (fun (f, o') ->
      (* prepend field and distribute to outer struct *)
      add_distribute_outer ~side:side_empty ~side_empty (TSComp (f.fcomp.cstruct, f.fcomp.cname, [])) (`Field (f, Offset.Unit.add_offset o' o)) (* Switch to side_empty. *)
    ) fields;

  if M.tracing then M.traceu "access" "add_distribute_outer"

(** The bits of field [f] at offset [o] in it, from the start of its struct or union: the first one, and the one after the last one if it is known.
    Those of a bit-field are the bits of its memory location: in a struct, all adjacent bit-fields of non-zero width (C11 3.14). *)
let rec field_bits (f: fieldinfo) (o: Offset.Unit.t): int * int option =
  let start = Cilfacade.fieldBitsOffsetOnly f in
  match f.fbitfield, o with
  | Some width, _ ->
    let is_bits g = GobOption.exists (fun width -> width > 0) g.fbitfield in
    let rec sequence = function
      | g :: _ as gs when is_bits g ->
        let bits, gs' = BatList.span is_bits gs in
        if List.exists (CilType.Fieldinfo.equal f) bits then bits else sequence gs'
      | _ :: gs -> sequence gs
      | [] -> [f]
    in
    let bits = if f.fcomp.cstruct then sequence f.fcomp.cfields else [f] in
    let last = BatList.last bits in
    (Cilfacade.fieldBitsOffsetOnly (List.hd bits), Some (Cilfacade.fieldBitsOffsetOnly last + Option.value last.fbitfield ~default:width))
  | None, `Field (g, o') ->
    let first, after = field_bits g o' in
    (start + first, Option.map ((+) start) after)
  | None, _ -> (* all elements of an array *)
    (start, Option.map (fun size -> start + 8 * Z.to_int size) (PointerArith.size_of f.ftype))

(** Whether two memory locations in one object or block may overlap. All elements of an array are one memory location. *)
let rec may_overlap (o1: Offset.Unit.t) (o2: Offset.Unit.t): bool =
  match o1, o2 with
  | `Index ((), o1'), `Index ((), o2') -> may_overlap o1' o2'
  | `Field (f1, o1'), `Field (f2, o2') when CilType.Fieldinfo.equal f1 f2 -> may_overlap o1' o2'
  | `Field (f1, o1'), `Field (f2, o2') when CilType.Compinfo.equal f1.fcomp f2.fcomp ->
    begin match field_bits f1 o1', field_bits f2 o2' with
      | (first1, after1), (first2, after2) ->
        let is_before after first = GobOption.exists (fun after -> after <= first) after in
        not (is_before after1 first2 || is_before after2 first1)
      | exception Cil.SizeOfError _ -> true
    end
  | _, _ -> true (* one contains the other, or the block is used at different types, whose positions in it are not known *)

(** Whether an offset is in a flexible array member, which may extend to other objects in a block. *)
let rec in_open_end: Offset.Unit.t -> bool = function
  | `Field (f, o) -> (Cil.isArrayType f.ftype && PointerArith.has_open_end f.ftype) || in_open_end o
  | `Index ((), o) -> in_open_end o
  | `NoOffset -> false

(** Type of the memory accessed through expression [e], if known.
    The access is through [e] as a pointer, usually [&lval]. *)
let access_type (e: exp): typ option =
  match Cil.unrollType (Cilfacade.typeOf e) with
  | TPtr (t, _) ->
    begin match Cil.unrollType t with
      | TVoid _ | TFun _ -> None
      | _ -> Some t
    end
  | _ -> None
  | exception Cilfacade.TypeOfError _ -> None

(** The sub-objects of an object of type [t] that an access of type [acc_t] at offset [o] may touch.
    An access is checked in the race trie against accesses at the same offset and at its prefixes and extensions,
    so if it does not stay in the sub-object that its offset names, it has to be recorded for the others that it reaches, too.

    + If the access stays in the sub-object that [o] names, this is the result. This includes accesses through a pointer to a smaller type.
    + If it leaves this sub-object, for example through a pointer to a larger type, by pointer arithmetic, or as a field of another structure,
      {!PointerArith.add} gives its bytes in the smallest sub-object around it that contains the access, and the result is all members and elements
      that overlap with these bytes, in a union those of every member.
    + All elements of an array are one memory location, and so are all objects of a block, whose index is left out: [alloc[1].f] is recorded as [alloc.f].
      If the objects end in a flexible array member, an object after the first one is recorded as the whole block, because this member may extend to it.
    + An access of unknown size (through [void *], e.g. by a library function) may touch everything from its start to the end of the object.
      If [block], other objects of the type may follow, so it may touch every member.
    + An access to a bit-field (no pointer can point to one) covers exactly that bit-field. *)
let reached_offsets ~(block: bool) (acc_t: typ option) (t: typ) (o: PreValueDomain.Offs.t): Offset.Unit.t list =
  let eight = Z.of_int 8 in
  let bits_of t = Option.map (Z.mul eight) (PointerArith.size_of t) in
  let position f = (* of a field in its structure, in bits *)
    match Cilfacade.fieldBitsOffsetOnly f with
    | b -> Some (Z.of_int b)
    | exception Cil.SizeOfError _ -> None
  in
  let index o = `Index ((), o) in
  let field f o = `Field (f, o) in
  (* The sub-objects of an object of type [t] that overlap with the bits from [lo] to before [end_], relative to the start of the object. *)
  let rec overlapping t (lo, end_): Offset.Unit.t list =
    let is_before_end x = GobOption.for_all (Z.lt x) end_ in
    if Z.leq lo Z.zero && (match end_, bits_of t with None, _ -> true | Some end_, Some size -> Z.geq end_ size | Some _, None -> false) then
      [`NoOffset]
    else
      match Cil.unrollType t with
      | TComp ({cfields; _}, _) ->
        let member (f: fieldinfo) =
          match position f, (match f.fbitfield with Some bits -> Some (Z.of_int bits) | None -> bits_of f.ftype) with
          | None, _ -> [field f `NoOffset]
          | Some start, size when is_before_end start && GobOption.for_all (fun size -> Z.lt lo (Z.add start size)) size ->
            if f.fbitfield <> None then
              [field f `NoOffset]
            else
              List.map (field f) (overlapping f.ftype (Z.sub lo start, Option.map (fun end_ -> Z.sub end_ start) end_))
          | _, _ -> []
        in
        begin match List.concat_map member cfields with
          | [] -> [`NoOffset] (* only padding *)
          | os -> os
        end
      | TArray (et, _, _) ->
        begin match bits_of et, end_ with
          | Some size, Some end_ when Z.equal (Z.fdiv lo size) (Z.fdiv (Z.pred end_) size) ->
            let start = Z.mul size (Z.fdiv lo size) in
            List.map index (overlapping et (Z.sub lo start, Some (Z.sub end_ start)))
          | _, _ -> [index `NoOffset]
        end
      | _ -> [`NoOffset]
  in
  let first i = Z.max Z.zero (fst (PointerArith.bounds i)) in
  let rec members ~width ~indexed t (o: PreValueDomain.Offs.t) =
    match o, Cil.unrollType t with
    | `NoOffset, _ -> [`NoOffset]
    | `Field (f, o), (TComp _ | TVoid _ (* block whose type is not known *)) -> List.map (field f) (members ~width ~indexed:false f.ftype o)
    | `Field _, _ -> [`NoOffset] (* The object is used as one of another type. *)
    | `Index (_, o), TArray (et, _, _) -> List.map index (members ~width ~indexed:true et o)
    | `Index (i, `Field (f, _)), _ when not indexed && not (PointerArith.is_zero i) && PointerArith.has_open_end (TComp (f.fcomp, [])) ->
      [`NoOffset] (* The flexible array member of an object before it may extend to here. *)
    | `Index (_, o), _ when not indexed -> members ~width ~indexed:true t o
    | `Index (b, _), _ -> overlapping t (Z.mul eight (first b), Some (Z.mul eight (Z.add (snd (PointerArith.bounds b)) width)))
  in
  let rec start ~indexed t (o: PreValueDomain.Offs.t) = (* the first bit of [o] *)
    match o, Cil.unrollType t with
    | `NoOffset, _ -> Z.zero
    | `Field (f, o), _ -> Z.add (Option.value (position f) ~default:Z.zero) (start ~indexed:false f.ftype o)
    | `Index (i, o), TArray (et, _, _) -> Z.add (Z.mul (Option.value (bits_of et) ~default:Z.zero) (first i)) (start ~indexed:true et o)
    | `Index (_, o), _ when not indexed -> start ~indexed:true t o
    | `Index (b, _), _ -> Z.mul eight (first b)
  in
  match Option.bind acc_t PointerArith.size_of with
  | Some width -> List.concat_map (members ~width ~indexed:false t) (PointerArith.add ~width ~target:None t o (PointerArith.zero ()))
  | None when block && not (PointerArith.has_open_end t) -> [`NoOffset]
  | None -> overlapping t (start ~indexed:false t o, None)

(** Add access to known variable with offsets or unknown variable from expression.
    [block] is whether the variable may be a block of several objects of its type. *)
let add ~side ~side_empty ?(block=true) e voffs =
  begin match voffs with
    | Some (v, o) -> (* known variable *)
      if M.tracing then M.traceli "access" "add var %a%a" CilType.Varinfo.pretty v Offset.Unit.pretty (Offset.Unit.of_offs o);
      List.iter (fun o -> add_one ~side (`Var v, o)) (reached_offsets ~block (access_type e) v.vtype o)
    | None -> (* unknown variable *)
      if M.tracing then M.traceli "access" "add type %a" CilType.Exp.pretty e;
      let ty = get_val_type e in (* extract old acc_typ from expression *)
      match ty with (* convert acc_typ to type-based Memo (components) *)
      | `Struct (c, o) ->
        let t = TComp (c, []) in
        reached_offsets ~block:false (access_type e) t (Offset.Poly.map_indices (fun () -> PreValueDomain.IndexDomain.top ()) o)
        |> List.iter (add_distribute_outer ~side ~side_empty (type_sig t)); (* distribute to variables and outer offsets *)
        begin match e, access_type e with
          | AddrOf (Mem _, NoOffset), Some acc_t when not (isArithmeticType acc_t) && not (get_bool "ana.race.different-types") ->
            (* A field that is accessed at another type may have only this type in common with another access. *)
            let is_field_type = match Offset.Unit.type_of ~base:t o with
              | field_t -> CilType.Typsig.equal (type_sig field_t) (type_sig acc_t)
              | exception Offset.Type_of_error _ -> false
            in
            if not is_field_type then
              add_distribute_outer ~side ~side_empty (type_sig acc_t) `NoOffset
          | _, _ -> ()
        end
      | `Type t when not !collect_direct_arithmetic && isArithmeticType t ->
        Assumptions.add ~tags:[Category Race] "Accesses of arithmetic types through pointers with unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to check them)"
      | `Type t -> add_distribute_outer ~side ~side_empty (type_sig t) `NoOffset (* distribute to variables and outer offsets *)
  end;
  if M.tracing then M.traceu "access" "add"


(** Distribute to {!AddrOf} of all read lvals in subexpressions. *)

let rec distribute_access_lval f lv =
  (* Use unoptimized AddrOf so RegionDomain.Reg.eval_exp knows about dereference *)
  (* f (mkAddrOf lv); *)
  f (AddrOf lv);
  distribute_access_lval_addr f lv

and distribute_access_lval_addr f lv =
  match lv with
  | (Var v, os) ->
    distribute_access_offset f os
  | (Mem e, os) ->
    distribute_access_offset f os;
    distribute_access_exp f e

and distribute_access_offset f = function
  | NoOffset -> ()
  | Field (_,os) ->
    distribute_access_offset f os
  | Index (e,os) ->
    distribute_access_exp f e;
    distribute_access_offset f os

and distribute_access_exp f = function
  (* Variables and address expressions *)
  | Lval lval ->
    distribute_access_lval f lval;

    (* Binary operators *)
  | BinOp (op,arg1,arg2,typ) ->
    distribute_access_exp f arg1;
    distribute_access_exp f arg2

  | UnOp (_,e,_)
  | Real e
  | Imag e
  | SizeOfE e
  | AlignOfE e ->
    distribute_access_exp f e

  (* The address operators, we just check the accesses under them *)
  | AddrOf lval | StartOf lval ->
    distribute_access_lval_addr f lval

  (* Most casts are currently just ignored, that's probably not a good idea! *)
  | CastE (_, t, exp) ->
    distribute_access_exp f exp
  | Question (b,t,e,_) ->
    distribute_access_exp f b;
    distribute_access_exp f t;
    distribute_access_exp f e

  | SizeOf t ->
    distribute_access_type f t

  | Const _
  | SizeOfStr _
  | AlignOf _
  | AddrOfLabel _ ->
    ()

and distribute_access_type f = function
  | TArray (et, len, _) ->
    Option.iter (distribute_access_exp f) len;
    distribute_access_type f et

  | TVoid _
  | TInt _
  | TFloat _
  | TPtr _
  | TFun _
  | TNamed _
  | TComp _
  | TEnum _
  | TBuiltin_va_list _ ->
    ()


(* Access table as Lattice. *)
(* (varinfo ->) offset -> type -> 2^(confidence, write, loc, e, acc) *)
module A =
struct
  include Printable.Std
  type t = {
    conf : int;
    kind : AccessKind.t;
    atomic : bool;
    node : Node.t;
    exp : CilType.Exp.t;
    acc : MCPAccess.A.t;
  } [@@deriving eq, ord, hash]

  let name () = "access"

  let pretty () {conf; kind; atomic; node; exp; acc} =
    let atomic_pretty = if atomic then " (atomic)" else "" in
    Pretty.dprintf "%d, %a%s, %a, %a, %a" conf AccessKind.pretty kind atomic_pretty CilType.Location.pretty (Node.location node) CilType.Exp.pretty exp MCPAccess.A.pretty acc

  include Printable.SimplePretty (
    struct
      type nonrec t = t
      let pretty = pretty
    end
    )

  let relift {conf; kind; atomic; node; exp; acc} =
    {conf; kind; atomic; node; exp; acc = MCPAccess.A.relift acc}
end

module AS =
struct
  include SetDomain.Make (A)

  let max_conf accs =
    accs |> elements |> List.map (fun {A.conf; _} -> conf) |> (BatList.max ~cmp:Int.compare)
end


(** Check if two accesses may race. *)
let may_race A.{kind; atomic; acc; _} A.{kind=kind2; atomic=atomic2; acc=acc2; _} =
  if atomic && atomic2 then
    false (* two atomic accesses do not race *)
  else
    match kind, kind2 with
    | Read, Read -> false (* two read/read accesses do not race *)
    | Free, _
    | _, Free when not (get_bool "ana.race.free") -> false
    | Call, _
    | _, Call when not (get_bool "ana.race.call") -> false
    | _, _ -> MCPAccess.A.may_race acc acc2 (* analysis-specific information excludes race *)

(** Access sets for race detection and warnings. *)
module WarnAccs =
struct
  type t = {
    node: AS.t; (** Accesses for current memo. From accesses at trie node corresponding to memo offset. *)
    prefix: AS.t; (** Accesses for all prefixes. From accesses to trie node ancestors. *)
    type_suffix: AS.t; (** Accesses for all type suffixes. From offset suffixes in other tries. *)
    type_suffix_prefix: AS.t; (** Accesses to all prefixes of all type suffixes. *)
  }

  let diff w1 w2 = {
    node = AS.diff w1.node w2.node;
    prefix = AS.diff w1.prefix w2.prefix;
    type_suffix = AS.diff w1.type_suffix w2.type_suffix;
    type_suffix_prefix = AS.diff w1.type_suffix_prefix w2.type_suffix_prefix;
  }

  let union_all w =
    AS.union
      (AS.union w.node w.prefix)
      (AS.union w.type_suffix w.type_suffix_prefix)

  let is_empty w =
    AS.is_empty w.node && AS.is_empty w.prefix && AS.is_empty w.type_suffix && AS.is_empty w.type_suffix_prefix

  let empty () =
    {node=AS.empty (); prefix=AS.empty (); type_suffix=AS.empty (); type_suffix_prefix=AS.empty ()}

  let pretty () w =
    Pretty.dprintf "{node = %a; prefix = %a; type_suffix = %a; type_suffix_prefix = %a}"
      AS.pretty w.node AS.pretty w.prefix AS.pretty w.type_suffix AS.pretty w.type_suffix_prefix
end

let group_may_race (warn_accs:WarnAccs.t) =
  if M.tracing then M.tracei "access" "group_may_race %a" WarnAccs.pretty warn_accs;
  (* BFS to traverse one component with may_race edges *)
  let rec bfs' warn_accs ~todo ~visited =
    let todo_all = WarnAccs.union_all todo in
    let visited' = AS.union visited todo_all in (* Add all todo accesses to component. *)
    let warn_accs' = WarnAccs.diff warn_accs todo in (* Todo accesses don't need to be considered as step targets, because they're already in the component. *)

    let step_may_race ~todo ~accs = (* step from todo to accs if may_race *)
      AS.fold (fun acc todo' ->
          AS.fold (fun acc' todo' ->
              if may_race acc acc' then
                AS.add acc' todo'
              else
                todo'
            ) accs todo'
        ) todo (AS.empty ())
    in
    (* Undirected graph of may_race checks:

                type_suffix_prefix
                        |
                        |
          type_suffix --+-- prefix
                     \  |  /
                      \ | /
                       node
                       / \
                       \_/

       Each undirected edge is handled by two opposite step_may_race-s.
       All missing edges are checked at other nodes by other group_may_race calls. *)
    let todo' : WarnAccs.t = {
      node = step_may_race ~todo:todo_all ~accs:warn_accs'.node;
      prefix = step_may_race ~todo:(AS.union todo.node todo.type_suffix) ~accs:warn_accs'.prefix;
      type_suffix = step_may_race ~todo:(AS.union todo.node todo.prefix) ~accs:warn_accs'.type_suffix;
      type_suffix_prefix = step_may_race ~todo:todo.node ~accs:warn_accs'.type_suffix_prefix
    }
    in

    if WarnAccs.is_empty todo' then
      (warn_accs', visited')
    else
      (bfs' [@tailcall]) warn_accs' ~todo:todo' ~visited:visited'
  in
  let bfs warn_accs todo = bfs' warn_accs ~todo ~visited:(AS.empty ()) in
  (* repeat BFS to find all components starting from node accesses *)
  let rec components comps (warn_accs:WarnAccs.t) =
    if AS.is_empty warn_accs.node then
      (comps, warn_accs)
    else (
      let acc = AS.choose warn_accs.node in
      let (warn_accs', comp) = bfs warn_accs {(WarnAccs.empty ()) with node=AS.singleton acc} in
      let comps' = comp :: comps in
      components comps' warn_accs'
    )
  in
  let (comps, warn_accs) = components [] warn_accs in
  if M.tracing then M.trace "access" "components %a" WarnAccs.pretty warn_accs;
  (* repeat BFS to find all prefix-type_suffix-only components starting from prefix accesses (symmetric) *)
  let rec components_cross comps ~prefix ~type_suffix =
    if AS.is_empty prefix then
      comps
    else (
      let prefix_acc = AS.choose prefix in
      let (warn_accs', comp) = bfs {(WarnAccs.empty ()) with prefix; type_suffix} {(WarnAccs.empty ()) with prefix=AS.singleton prefix_acc} in
      if M.tracing then M.trace "access" "components_cross %a" WarnAccs.pretty warn_accs';
      let comps' =
        if AS.cardinal comp > 1 then
          comp :: comps
        else
          comps (* ignore self-race prefix_acc component, self-race checked at prefix's level *)
      in
      components_cross comps' ~prefix:warn_accs'.prefix ~type_suffix:warn_accs'.type_suffix
    )
  in
  let components_cross = components_cross comps ~prefix:warn_accs.prefix ~type_suffix:warn_accs.type_suffix in
  if M.tracing then M.traceu "access" "group_may_race";
  components_cross

let race_conf accs =
  assert (not (AS.is_empty accs)); (* group_may_race should only construct non-empty components *)
  if AS.cardinal accs = 1 then ( (* singleton component *)
    let acc = AS.choose accs in
    if may_race acc acc then (* self-race *)
      Some (acc.conf)
    else
      None
  )
  else
    Some (AS.max_conf accs)

let is_all_safe = ref true

(* Commenting your code is for the WEAK! *)
let incr_summary ~safe ~vulnerable ~unsafe grouped_accs =
  (* ignore(printf "Checking safety of %a:\n" d_memo (ty,lv)); *)
  let safety =
    grouped_accs
    |> List.filter_map race_conf
    |> (function
        | [] -> None
        | confs -> Some (BatList.max confs)
      )
  in
  match safety with
  | None -> incr safe
  | Some n when n >= 100 -> is_all_safe := false; incr unsafe
  | Some n -> is_all_safe := false; incr vulnerable

module InterferenceGraph =
struct
  include Graph.Imperative.Graph.Concrete (A)

  let of_accesses (accs : AS.t) =
    let graph = create () in
    AS.iter (fun acc -> add_vertex graph acc) accs;
    let accs_list = AS.elements accs in
    let rec loop = function
      | [] -> ()
      | a :: rest as l ->
        List.iter (fun b ->
            if may_race a b then
              add_edge graph a b
          ) l;
        loop rest
    in
    loop accs_list;
    graph
end
module InterferenceGraphColoring = Goblint_ocamlgraph.Coloring.Make (InterferenceGraph)
module ColorMap = Map.Make (Goblint_ocamlgraph.Coloring.Color)

let coloring_module =
  lazy (
    let open InterferenceGraphColoring in
    match get_string "ana.race.graph-coloring" with
    | "none" -> None
    | "greedy" -> Some (module Greedy: Algorithm)
    | "dsatur" -> Some (module Dsatur)
    | "rlf" -> Some (module Rlf)
    | "optimal" -> Some (module Optimal)
    | _ -> assert false
  )

let print_accesses memo grouped_accs =
  let allglobs = get_bool "allglobs" in
  let race_threshold = get_int "warn.race-threshold" in
  let msgs race_accs =
    let acc_msg ?(indent="") A.{conf; kind; atomic; node; exp; acc} =
      let acc_doc () =
        if MCPAccess.A.should_print acc then
          dprintf " with %a" MCPAccess.A.pretty acc
        else
          nil
      in
      let atomic_prefix = if atomic then "atomic " else "" in
      let doc = dprintf "%s%s%a%t (conf. %d)  (exp: %a)" indent atomic_prefix AccessKind.pretty kind acc_doc conf d_exp exp in
      (doc, Some (Messages.Location.Node node))
    in
    match coloring_module with
    | lazy None ->
      AS.elements race_accs
      |> List.map acc_msg
    | lazy (Some (module Coloring: InterferenceGraphColoring.Algorithm)) ->
      let (self_race_accs, race_accs) = AS.partition (fun a -> may_race a a) race_accs in
      let self_race_msgs =
        if AS.is_empty self_race_accs then
          []
        else (
          let header = (dprintf "Self-races:", None) in
          let accs_msgs = AS.elements self_race_accs |> List.map (acc_msg ~indent:"  ") in
          header :: accs_msgs
        )
      in
      let race_msgs = (* non-self races *)
        let graph = InterferenceGraph.of_accesses race_accs in
        let coloring = Coloring.color graph in
        let add_to_map acc map =
          let c = InterferenceGraphColoring.H.find coloring acc in
          ColorMap.update c (function
              | None -> Some [acc]
              | Some accs -> Some (acc :: accs)
            ) map
        in
        let color_map = AS.fold add_to_map race_accs ColorMap.empty in
        ColorMap.bindings color_map
        |> List.concat_map (fun (color, accs) ->
            let header = (dprintf "Safe subset %d:" color, None) in
            let accs_msgs = accs |> List.rev |> List.map (acc_msg ~indent:"  ") in (* reverse because add_to_map adds reversed *)
            header :: accs_msgs
          )
      in
      self_race_msgs @ race_msgs
  in
  let group_loc = match memo with
    | (`Var v, _) -> Some (M.Location.CilLocation v.vdecl) (* TODO: offset location *)
    | (`Type _, _) -> None (* TODO: type location *)
  in
  grouped_accs
  |> List.fold_left (fun safe_accs accs ->
      match race_conf accs with
      | None ->
        AS.union safe_accs accs (* group all safe accs together for allglobs *)
      | Some conf ->
        let severity: Messages.Severity.t =
          if conf >= race_threshold then
            Warning
          else
            Info
        in
        M.msg_group severity ?loc:group_loc ~category:Race "Memory location %a (race with conf. %d)" Memo.pretty memo conf (msgs accs);
        safe_accs
    ) (AS.empty ())
  |> (fun safe_accs ->
      if allglobs && not (AS.is_empty safe_accs) then
        M.msg_group Success ?loc:group_loc ~category:Race "Memory location %a (safe)" Memo.pretty memo (msgs safe_accs)
    )

let warn_global ~safe ~vulnerable ~unsafe warn_accs memo =
  let grouped_accs = group_may_race warn_accs in (* do expensive component finding only once *)
  incr_summary ~safe ~vulnerable ~unsafe grouped_accs;
  print_accesses memo grouped_accs
