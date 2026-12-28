(** Symbolic lockset domain. *)

open GoblintCil

(** Path from a variable to the memory at an address. *)
module Path =
struct
  type step =
    | Var of CilType.Varinfo.t
    | Deref
    | Cast of CilType.Typ.t (** To a pointer to objects of another type. *)
    | Field of CilType.Fieldinfo.t
    | Index of CilType.Exp.t * (bool [@equal fun _ _ -> true]) (** Whether the element is certainly in the array. An index that is added to a pointer may leave it for another row of a matrix. *)
  [@@deriving eq]

  type t = step list

  (** Type of the objects that the pointer [e] points to.
      @raise Exit if [e] is not a pointer. *)
  let target_type e =
    match unrollType (Cilfacade.typeOf e) with
    | TPtr (t, _) -> t
    | _ -> raise Stdlib.Exit

  let rec address e path =
    match e with
    | AddrOf lval -> memory lval path
    | StartOf lval -> memory lval (Index (zero, true) :: path)
    | BinOp ((IndexPI | PlusPI), StartOf lval, i, _) ->
      let in_array = match getInteger (constFold true i), unrollType (Cilfacade.typeOfLval lval) with
        | Some i, TArray (_, len, _) ->
          begin match lenOfArray len with
            | len -> Z.sign i >= 0 && Z.lt i (Z.of_int len)
            | exception LenOfArray -> false
          end
        | _, _ -> false
      in
      memory lval (Index (i, in_array) :: path)
    | Lval lval -> memory lval (Deref :: path)
    | CastE (_, t, e') ->
      let target = target_type e and target' = target_type e' in
      let same_type = CilType.Typsig.equal (typeSigWithAttrs (fun _ -> []) target) (typeSigWithAttrs (fun _ -> []) target') in
      let stays_inside = path = [] && bitsSizeOf target <= bitsSizeOf target' in
      address e' (if same_type || stays_inside then path else Cast t :: path)
    | _ -> raise Stdlib.Exit
  and memory (host, o) path: t =
    let rec offset = function
      | NoOffset -> path
      | Field (f, o) -> Field f :: offset o
      | Index (i, o) -> Index (i, true) :: offset o
    in
    match host with
    | Var v -> Var v :: offset o
    | Mem e -> address e (offset o)

  (** Path to the memory at the address [e]. [None] if [e] contains arithmetic other than from the first element of an array. *)
  let of_address e =
    match address e [] with
    | path -> Some path
    | exception (Stdlib.Exit | SizeOfError _ | Cilfacade.TypeOfError _) -> None

  (** Whether the steps lead to a part of the object where they start. *)
  let stays_inside: t -> bool = List.for_all (function
      | Field _ | Index _ -> true
      | Var _ | Deref | Cast _ -> false
    )

  (** Whether the steps do not leave the array element where they start for another element. *)
  let stays_in_element path = stays_inside path && List.for_all (function
      | Index (_, in_array) -> in_array
      | _ -> true
    ) path
end

(** Index in the offset of a symbolic lock. *)
module Idx =
struct
  include Printable.StdLeaf
  type t =
    | Const of Z.t
    | Star (** Same index as in the address of the access. Corresponds to star_0 in ASE16 paper, multiple star indices not supported in this implementation. *)
  [@@deriving eq, ord, hash]
  let name () = "symbolic lock index"

  let show = function
    | Const i -> Z.to_string i
    | Star -> "*"

  include Printable.SimpleShow (
    struct
      type nonrec t = t
      let show = show
    end
    )

  let to_int = function
    | Const i -> Some i
    | Star -> None
  let equal_to i = function
    | Const j -> if Z.equal i j then `Eq else `Neq
    | Star -> `Top
end

module Offs = Offset.MakePrintable (Idx)

(** Mutex in the same struct as the accessed memory: the offset of the mutex in the struct. *)
module PLock =
struct
  include Offs
  let name () = "p-lock"

  let show o = "*" ^ show o
  include Printable.SimpleShow (
    struct
      type nonrec t = t
      let show = show
    end
    )
end

(** Mutex in an array, with the same index as the accessed memory in another array. *)
module ILock =
struct
  include Mval.MakePrintable (Offs)
  let name () = "i-lock"
end

(** Symbolic locks of an access: descriptions of a mutex relative to the accessed memory, by which this memory determines the mutex.
    So, two threads that access the same memory with the same symbolic lock hold the same mutex. *)
module Lock =
struct
  include Printable.Either (PLock) (ILock)

  (** Offset for a path that consists of fields and constant indices. *)
  let rec to_offs: Path.t -> Offs.t option =
    let open GobOption.Syntax in
    function
    | [] -> Some `NoOffset
    | Field f :: path ->
      let+ o = to_offs path in
      `Field (f, o)
    | Index (i, _) :: path ->
      let* i = getInteger (constFold true i) in
      let+ o = to_offs path in
      `Index (Idx.Const i, o)
    | (Var _ | Deref | Cast _) :: _ -> None

  (** The mutex is in the smallest object that contains both, and this object is a struct or a union.
      The accessed memory determines the object because two objects of the same such type do not overlap.
      If [from_start], then the access may cover more than the object at its address, but stays in the structure of which this is a member. *)
  let rec in_same_struct ~from_start (access: Path.t) (mutex: Path.t) =
    match access, mutex with
    | step :: access, step' :: mutex when Path.equal_step step step' -> in_same_struct ~from_start access mutex
    | [], _ when from_start -> None
    | _, Field _ :: _ when Path.stays_inside access -> Option.map (fun o -> `Left o) (to_offs mutex)
    | _, _ -> None

  (** The mutex is in an array variable or in an array in a struct variable, and has the index of the accessed memory in another such array.
      The accessed memory determines its index, and the variable of the mutex must be one object for all threads. *)
  let with_same_index ~must_be_equal ~is_unique (access: Path.t) (mutex: Path.t) =
    let rec split fields: Path.t -> _ = function
      | Field f :: path when f.fcomp.cstruct -> split (f :: fields) path (* members of a union overlap *)
      | Index (i, _) :: path -> Some (fields, i, path)
      | _ -> None
    in
    match access, mutex with
    | Var _ :: access, Var m :: mutex when is_unique m ->
      begin match split [] access, split [] mutex with
        | Some (_, i, access), Some (fields, i', mutex) when Path.stays_in_element access && must_be_equal i i' ->
          Option.map (fun o -> `Right (m, List.fold_left (fun o f -> `Field (f, o)) (`Index (Idx.Star, o)) fields)) (to_offs mutex)
        | _, _ -> None
      end
    | _, _ -> None
end


module Symbolic =
struct
  (* TODO: use SetDomain.Reverse *)
  module S = SetDomain.ToppedSet (CilType.Exp) (struct let topname = "All mutexes" end)
  include Lattice.Reverse (S)

  (** The expressions that are known to be equal to [e], and [e]. *)
  let equal_exps (ask: Queries.ask) e =
    let equal_exps e = match ask.f (EqualSet e) with
      | es when Queries.ES.(is_top es || is_bot es) -> [e]
      | es -> e :: Queries.ES.elements es
    in
    List.concat_map equal_exps (equal_exps e) (* the second time for pointers and indices in the equal expressions *)
    |> List.sort_uniq CilType.Exp.compare

  let add ask e st =
    List.fold_left (fun st e -> match stripCasts e with
        | AddrOf _ as e -> S.add e st
        | _ -> st
      ) st (equal_exps ask e)

  let remove (ask: Queries.ask) e st =
    let pt_e = ask.f (Queries.MayPointTo e) in
    S.filter (fun l ->
        let pt_l = ask.f (Queries.MayPointTo l) in
        Queries.AD.is_bot (Queries.AD.meet pt_e pt_l)
      ) st

  let filter = S.filter
  let fold = S.fold
end
