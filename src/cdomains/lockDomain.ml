(** Lockset domains. *)

open struct
  module MvalZ = Mval.Z (* So we can define MustLock using Mval.Z after redefining Mval *)
end

module IndexDomain = ValueDomain.IndexDomain
module Mval = ValueDomain.Mval
module Addr = ValueDomain.Addr

module MustLock =
struct
  include MvalZ

  let of_var v: t = (v, `NoOffset)

  let of_mval ((v, o): Mval.t): t =
    (v, Offset.Poly.map_indices (fun i -> IndexDomain.to_int i |> Option.get) o)

  let of_addr (addr : Addr.t) : t option =
    match addr with
    | Addr mv when Mval.is_definite mv -> Some (of_mval mv)
    | _ -> None

  let to_mval ((v, o): t): Mval.t =
    (v, Offset.Poly.map_indices IndexDomain.of_int o)

  (** Whether the size of the objects that the indices in an offset count follows from the type [t] of the object it starts from.
      It does not for an allocated block or for an index that was added to a pointer to a struct as a [char] pointer:
      there it depends on the type of the pointer. *)
  let rec has_known_index_sizes (t: GoblintCil.typ) (o: ValueDomain.Offs.t) =
    match o with
    | `NoOffset -> true
    | `Field (f, o) -> has_known_index_sizes f.ftype o
    | `Index (_, o) ->
      match GoblintCil.unrollType t with
      | TArray (t, _, _) ->
        let is_member =
          match o, GoblintCil.unrollType t with
          | `Field (f, _), TComp (c, _) -> CilType.Compinfo.equal f.fcomp c
          | `Field _, _ -> false
          | _, _ -> true
        in
        is_member && has_known_index_sizes t o
      | _ -> false

  (** Whether the lock is at the address [mv], [None] if this is not known.

      A lock and an address with different offsets may be the same:
      [s] and [s.a.m] if [a] is the first member of [s] and [m] is the first member of [a], or two members of a union.
      If the size of the objects that an index counts is not known, different constant indices are assumed to stand for different elements,
      unless the address has an unknown index or the offsets suggest that the indices count objects of different types. *)
  let semantic_equal_mval (ml: t) (mv: Mval.t): bool option =
    let element t =
      match GoblintCil.unrollType t with
      | TArray (t, _, _) -> t
      | t -> t
    in
    let is_const p i = GobOption.exists p (IndexDomain.to_int i) in
    let is_zero = is_const (Z.equal Z.zero) in
    let is_positive = is_const (fun i -> Z.compare i Z.zero > 0) in
    let is_same_const i i' = is_const (fun i -> is_const (Z.equal i) i') i in
    let is_other_const i i' = is_const (fun i -> is_const (fun i' -> not (Z.equal i i')) i') i in
    let is_definite = Mval.is_definite mv in
    (* Whether the rest of the offset after an index suggests that both indices count objects of the same type. *)
    let is_same_step (o: ValueDomain.Offs.t) (o': ValueDomain.Offs.t) =
      match o, o' with
      | `NoOffset, `NoOffset
      | `Index _, `Index _ -> true
      | `Field (f, _), `Field (f', _) -> CilType.Compinfo.equal f.fcomp f'.fcomp
      | _, _ -> false
    in
    (* Compare the offset [o] from an object of type [t] with the offset [o'] from an object of type [t'] at the same address. *)
    let rec equal t (o: ValueDomain.Offs.t) t' (o': ValueDomain.Offs.t) =
      match o, o' with
      | `Field (f, o), `Field (f', o') when CilType.Fieldinfo.equal f f' -> equal f.ftype o f.ftype o'
      | _, _ when has_known_index_sizes t o && has_known_index_sizes t' o' ->
        begin try ValueDomain.Offs.semantic_equal ~typ1:t o ~typ2:t' o'
          with GoblintCil.SizeOfError _ -> None
        end
      (* different elements *)
      | `Index (i, o), `Index (i', o') when is_definite && is_other_const i i' && is_same_step o o' -> Some false
      | `Index (i, (`Field _ as o)), (`Field _ as o')
      | (`Field _ as o'), `Index (i, (`Field _ as o)) when is_definite && is_positive i && is_same_step o o' -> Some false
      | `Index (i, _), `NoOffset
      | `NoOffset, `Index (i, _) when is_definite && is_positive i -> Some false
      (* the first element *)
      | `Index (i, o), _ when is_zero i -> equal (element t) o t' o'
      | _, `Index (i', o') when is_zero i' -> equal t o (element t') o'
      (* the same element *)
      | `Index (i, `NoOffset), `Index (i', `NoOffset) when is_same_const i i' -> Some true
      | `Index (i, o), `Index (i', o') when is_same_const i i' && is_same_step o o' -> equal (element t) o (element t') o'
      | _, _ -> None
    in
    let (v, o) = to_mval ml in
    let (v', o') = mv in
    if CilType.Varinfo.equal v v' then
      equal v.vtype o v'.vtype o'
    else
      Some false
end

module MustLockset =
struct
  include SetDomain.Reverse (SetDomain.ToppedSet (MustLock) (struct let topname = "All mutexes" end))

  let all (): t = `Top
  let is_all (set: t) = set = `Top

  (** Remove every lock that may be at the address [mv]. *)
  let remove_mval (mv: Mval.t) (set: t) =
    if is_all set then
      set
    else
      filter (fun ml -> MustLock.semantic_equal_mval ml mv = Some false) set
end

(* true means exclusive lock and false represents reader lock*)
module RW   = BoolDomain.MayBool (* TODO: name booleans? *)

(* pair Addr and RW; also change pretty printing*)
module MakeRW (P: Printable.S) =
struct
  include Printable.Prod (P) (RW)

  let pretty () (a, write) =
    if write then
      P.pretty () a
    else
      GoblintCil.Pretty.dprintf "read lock %a" P.pretty a

  include Printable.SimplePretty (
    struct
      type nonrec t = t
      let pretty = pretty
    end
    )
end

module MvalRW = MakeRW (Mval)
module AddrRW = MakeRW (Addr)
module MustLockRW = MakeRW (MustLock)

module MustLocksetRW =
struct
  include SetDomain.Reverse (SetDomain.ToppedSet (MustLockRW) (struct let topname = "All mutexes" end))
  let name () = "lockset"

  let add_mval_rw ((mv, rw): MvalRW.t) (set: t) =
    if Addr.Mval.is_definite mv then
      add (MustLock.of_mval mv, rw) set
    else
      set

  let mem_mval (mv: Mval.t) (set: t) =
    if Mval.is_definite mv then (
      let ml = MustLock.of_mval mv in
      mem (ml, true) set || mem (ml, false) set
    )
    else
      false

  let all (): t = `Top
  let is_all (set: t) = set = `Top

  (** A lock in the set that is definitely at the address [mv], the one with the same offset if there is one. *)
  let find_mval (mv: Mval.t) (set: t): Mval.t option =
    if mem_mval mv set then
      Some mv
    else if is_all set then
      None
    else
      fold (fun (ml, _) acc ->
          if MustLock.semantic_equal_mval ml mv = Some true then Some (MustLock.to_mval ml) else acc
        ) set None

  (** Remove every lock that may be at the address [mv]. *)
  let remove_mval (mv: Mval.t) (set: t) =
    if is_all set then
      set
    else
      filter (fun (ml, _) -> MustLock.semantic_equal_mval ml mv = Some false) set

  let to_must_lockset (ls: t): MustLockset.t =
    let f (ml, _) set = MustLockset.add ml set in
    fold f ls (MustLockset.empty ())
end

module MustMultiplicity = struct
  (* the maximum multiplicity which we keep track of precisely *)
  let max_count () = 4

  module Count = Lattice.Reverse (
      Lattice.Chain (
      struct
        let n () = max_count () + 1
        let names x = if x = max_count () then Format.asprintf ">= %d" x else Format.asprintf "%d" x
      end
      )
    )

  include MapDomain.MapTop_LiftBot (MustLock) (Count)

  let name () = "multiplicity"

  let increment v x =
    let current = find v x in
    if current = max_count () then
      x
    else
      add v (current + 1) x

  let increment mv m =
    if Addr.Mval.is_definite mv then
      increment (MustLock.of_mval mv) m
    else
      m

  let decrement v x =
    let current = find v x in
    if current = 0 then
      (x, true)
    else
      (add v (current - 1) x, current - 1 = 0) (* TODO: remove if 0? *)

  let decrement mv m =
    let may_be_at ml = MustLock.semantic_equal_mval ml mv <> Some false in
    if Addr.Mval.is_definite mv && not (exists (fun ml _ -> may_be_at ml) m) then
      decrement (MustLock.of_mval mv) m
    else
      (* TODO: non-definite should also decrement (to 0)? *)
      fold (fun ml _ (m, rmed) ->
          if may_be_at ml then (
            let (m', rmed') = decrement ml m in
            (m', rmed || rmed')
          )
          else
            (m, rmed)
        ) m (m, false)
end

module MayLocksetNoRW =
struct
  include PreValueDomain.AD
end
