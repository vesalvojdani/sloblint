(** Memory accesses and their manipulation. *)

open GoblintCil
open Pretty
open GobConfig

module M = Messages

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

module TSH = Hashtbl.Make (CilType.Typsig)

let typeVar  = TSH.create 101
let typeIncl = TSH.create 101
let collect_direct_arithmetic = ref false

let init (f:file) =
  collect_direct_arithmetic := get_bool "ana.race.direct-arithmetic";
  let visited_vars = Hashtbl.create 100 in
  let add tsh t v =
    let rec add' ts =
      TSH.add tsh ts v;
      (* Account for aliasing to any level of array.
         See 06-symbeq/50-type_array_via_ptr_rc.c. *)
      match ts with
      | TSArray (ts', _, _) -> add' ts'
      | _ -> ()
    in
    if not (is_ignorable_type t) then
      add' (typeSig t)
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
    | `Type t -> (`Type (Cil.typeSig t), `NoOffset)

  let to_mval: t -> Mval.Unit.t option = function
    | (`Var v, o) -> Some (v, o)
    | (`Type _, _) -> None

  let add_offset ((vt, o): t) o2: t = (vt, Offset.Unit.add_offset o o2)
end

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
          | Mem e -> f (Lazy.force fb) (* TODO: type of Mem doesn't have to be the fallback type if offsets present? *)
        end
    end
  | SizeOf _ | SizeOfE _ | SizeOfStr _ | AlignOf _ | AlignOfE _ | AddrOfLabel _  ->
    `Type (uintType) (* TODO: Correct types from typeOf? *)
  | UnOp (_,_,t) -> `Type t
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
  List.iter (fun v ->
      (* same offset, but on variable *)
      add_one ~side:side_empty (`Var v, o) (* Switch to side_empty. *)
    ) vars;

  (* recursively distribute to fields containing the type *)
  let fields = TSH.find_all typeIncl ts in
  List.iter (fun f ->
      (* prepend field and distribute to outer struct *)
      add_distribute_outer ~side:side_empty ~side_empty (TSComp (f.fcomp.cstruct, f.fcomp.cname, [])) (`Field (f, o)) (* Switch to side_empty. *)
    ) fields;

  if M.tracing then M.traceu "access" "add_distribute_outer"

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

    The indices in [o] are given by their bounds, [None] if they are not known. What they count is described at [ValueDomain.PointerArith].
    The bits that the access may touch are computed from the start of each sub-object on the way, from the declared types:
    + If the access stays in the sub-object that [o] names, this is the result. This includes accesses through a pointer to a smaller type.
    + If it leaves this sub-object, for example through a pointer to a larger type, by pointer arithmetic, or as a field of another structure,
      the smallest sub-object around it that contains the access is used, and there all members and elements that overlap with these bits,
      in a union those of every member.
    + An index that is not known is taken to be in the bounds of its array.
      All elements of an array are one memory location, and so are all objects of a block, whose index is left out: [alloc[1].f] is recorded as [alloc.f].
    + An access of unknown size (through [void *], e.g. by a library function) may touch everything from its start to the end of the object.
      If [block], other objects of the type may follow, so it may touch every member.
    + An access to a bit-field (no pointer can point to one) covers exactly that bit-field. *)
let reached_offsets ~(block: bool) (acc_t: typ option) (t: typ) (o: (Z.t * Z.t) option Offset.t): Offset.Unit.t list =
  let size_of t = (* in bits *)
    match Cil.unrollType t with
    | TArray (_, len, _) when (match Cil.lenOfArray len with 0 -> true | _ -> false | exception Cil.LenOfArray -> true) -> None
    | TFun _ -> None
    | t -> try Some (Z.of_int (Cil.bitsSizeOf t)) with Cil.SizeOfError _ | Errormsg.Error -> None
  in
  let position f = (* of a field in its structure, in bits *)
    match Cilfacade.fieldBitsOffsetOnly f with
    | b -> Some (Z.of_int b)
    | exception (Cil.SizeOfError _ | Errormsg.Error) -> None
  in
  (* The bits from [fst] to before [snd], relative to the start of an object. [None] is unbounded. *)
  let shift d = Option.map (Z.add d) in
  let shift_range d (lo, end_) = match d with
    | Some d -> (shift d lo, shift d end_)
    | None -> (None, None)
  in
  (* The size of an object that ends in an array without length is not bounded, but it matters only where the object ends the block. *)
  let rec open_end t = match Cil.unrollType t with
    | TArray _ as t -> size_of t = None
    | TComp ({cstruct = true; cfields = (_ :: _) as cfields; _}, _) -> open_end (BatList.last cfields).ftype
    | _ -> false
  in
  let fits ~at_end t (lo, end_) =
    (match lo with Some lo -> Z.geq lo Z.zero | None -> false)
    && (at_end && open_end t || match end_, size_of t with
      | Some end_, Some size -> Z.leq end_ size
      | _, _ -> false)
  in
  let index o = `Index ((), o) in
  let field f o = `Field (f, o) in
  (* The sub-objects of an object of type [t] that overlap with a range of bits. *)
  let rec overlapping t ((lo, end_) as range): Offset.Unit.t list =
    let starts_before x = match lo with Some lo -> Z.lt lo x | None -> true in
    let ends_after x = match end_ with Some end_ -> Z.gt end_ x | None -> true in
    let is_whole = (match lo with Some lo -> Z.leq lo Z.zero | None -> true) && (match end_, size_of t with
        | None, _ -> true
        | Some end_, Some size -> Z.geq end_ size
        | Some _, None -> false)
    in
    if is_whole then
      [`NoOffset]
    else
      match Cil.unrollType t with
      | TComp ({cfields; _}, _) ->
        let member (f: fieldinfo) =
          match position f with
          | None -> [field f `NoOffset]
          | Some start ->
            let size = match f.fbitfield with
              | Some bits -> Some (Z.of_int bits)
              | None -> size_of f.ftype
            in
            if ends_after start && (match size with Some size -> starts_before (Z.add start size) | None -> true) then
              if f.fbitfield <> None then [field f `NoOffset] else List.map (field f) (overlapping f.ftype (shift_range (Some (Z.neg start)) range))
            else
              []
        in
        begin match List.concat_map member cfields with
          | [] -> [`NoOffset] (* only padding *)
          | os -> os
        end
      | TArray (et, _, _) ->
        begin match size_of et, lo, end_ with
          | Some size, Some lo, Some end_ when Z.gt size Z.zero && Z.equal (Z.fdiv lo size) (Z.fdiv (Z.pred end_) size) ->
            let start = Z.mul size (Z.fdiv lo size) in
            List.map index (overlapping et (Some (Z.sub lo start), Some (Z.sub end_ start)))
          | _, _, _ -> [index `NoOffset]
        end
      | _ -> [`NoOffset]
  in
  let start = (Some Z.zero, match acc_t with
    | Some t when not (Cil.isVoidType t) -> size_of t
    | _ -> None)
  in
  let settle ~at_end t range =
    (range, if fits ~at_end t range then Some (overlapping t range) else None)
  in
  (* The bits that the access at offset [o] may touch, from the start of the object of type [t], and the sub-objects that overlap with them, if it stays in the object.
     [indexed] is whether the object is the target of an index, [at_end] whether it ends where the whole object ends. *)
  let rec go ~at_end ~indexed t (o: (Z.t * Z.t) option Offset.t) =
    match o with
    | `NoOffset -> settle ~at_end t start
    | `Field (f, o') ->
      let same_comp = match Cil.unrollType t with
        | TComp (c, _) -> CilType.Compinfo.equal c f.fcomp
        | _ -> false
      in
      let at_end' = at_end && (not f.fcomp.cstruct || CilType.Fieldinfo.equal f (BatList.last f.fcomp.cfields)) in
      let range, reached = match f.fbitfield with
        | Some bits when o' = `NoOffset -> ((Some Z.zero, Some (Z.of_int bits)), Some [`NoOffset])
        | _ -> go ~at_end:at_end' ~indexed:false f.ftype o'
      in
      let range = shift_range (position f) range in
      begin match reached with
        | Some os when same_comp -> (range, Some (List.map (field f) os))
        | _ -> settle ~at_end t range
      end
    | `Index (i, o') ->
      let times size (lo, end_) (lo', end_') = match size with (* the range [(lo', end_')] in the objects of [size] bits from [lo] to [end_] *)
        | Some size -> (shift (Z.mul size lo) lo', shift (Z.mul size end_) end_')
        | None -> (None, None)
      in
      match Cil.unrollType t with
      | TArray (et, len, _) ->
        let length = match Cil.lenOfArray len with 0 -> None | len -> Some (Z.of_int len) | exception Cil.LenOfArray -> None in
        let i = match i, length with
          | Some (lo, hi), _ when Z.equal lo hi -> Some (lo, hi)
          | Some (lo, hi), Some length when Z.lt lo length && Z.geq hi Z.zero -> Some (Z.max lo Z.zero, Z.min hi (Z.pred length))
          | _, Some length -> Some (Z.zero, Z.pred length)
          | _, None -> None
        in
        let in_bounds = match i, length with
          | Some (lo, hi), Some length -> Z.leq Z.zero lo && Z.lt hi length
          | Some (lo, _), None -> Z.leq Z.zero lo && at_end
          | None, _ -> at_end
        in
        let range', reached = go ~at_end:(at_end && length = None) ~indexed:true et o' in
        let range = match i with
          | Some i -> times (size_of et) i range'
          | None -> ((match range' with (Some lo, _) when Z.geq lo Z.zero -> Some Z.zero | _ -> None), None)
        in
        begin match reached with
          | Some os when in_bounds -> (range, Some (List.map index os))
          | _ -> settle ~at_end t range
        end
      | _ when indexed -> (* a byte index *)
        let range', _ = match o' with
          | `NoOffset -> (start, None)
          | _ -> go ~at_end:false ~indexed:true voidType o'
        in
        let eight = Z.of_int 8 in
        let last = Option.map (fun size -> Z.pred (Z.div size eight)) (size_of t) in
        let i = match i, last with
          | Some (lo, hi), _ when Z.equal lo hi -> Some (lo, hi)
          | Some (lo, hi), Some last when Z.leq lo last && Z.geq hi Z.zero -> Some (Z.max lo Z.zero, Z.min hi last)
          | _, Some last -> Some (Z.zero, last)
          | _, None -> None
        in
        settle ~at_end t (match i with Some i -> times (Some eight) i range' | None -> (None, None))
      | _ -> (* an index into an object that is not an array counts objects of its type *)
        let range', reached = go ~at_end ~indexed:true t o' in
        match i with
        | Some (lo, hi) when Z.equal lo Z.zero && Z.equal hi Z.zero -> (range', reached)
        | _ -> settle ~at_end t (match i with Some i -> times (size_of t) i range' | None -> (None, None))
  in
  let t = match Cil.unrollType t, o with
    | TVoid _, (`Field (f, _) | `Index (_, `Field (f, _))) -> TComp (f.fcomp, []) (* block whose type is not known *)
    | t, _ -> t
  in
  (* The index of an object in a block is left out. *)
  let is_first, o = match Cil.unrollType t, o with
    | TArray _, _ -> (true, o)
    | _, `Index (i, o') ->
      let zero = Some (Z.zero, Z.zero) in
      (i = zero, if o' = `NoOffset then `NoOffset else `Index (zero, o'))
    | _, _ -> (true, o)
  in
  let in_field = match o with `Field _ | `Index (_, `Field _) -> true | _ -> false in
  if not is_first && not in_field && (open_end t || Cil.isVoidType t) then
    [`NoOffset] (* Behind the first object, there are not other objects of its type. *)
  else
    match go ~at_end:true ~indexed:false t o, size_of t with
    | (_, Some os), _ -> os
    | ((Some lo, _), None), Some size when not block && Z.leq Z.zero lo && Z.lt lo size -> overlapping t (Some lo, Some size)
    | _, _ -> [`NoOffset]

(** Add access to known variable with offsets or unknown variable from expression.
    The indices in the offset are given by their bounds, see {!reached_offsets}.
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
        reached_offsets ~block:false (access_type e) t (Offset.Poly.map_indices (fun () -> None) o)
        |> List.iter (add_distribute_outer ~side ~side_empty (Cil.typeSig t)) (* distribute to variables and outer offsets *)
      | `Type t when not !collect_direct_arithmetic && isArithmeticType t -> ()
      | `Type t -> add_distribute_outer ~side ~side_empty (Cil.typeSig t) `NoOffset (* distribute to variables and outer offsets *)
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
