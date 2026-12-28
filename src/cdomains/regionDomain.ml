(** Domain of the region analysis: names of sub-objects of owner variables, name
    sets with the fresh component [•], the flow-insensitive partition of owners,
    and the flow-sensitive state of tracked variables.

    Owner variables are globals, address-taken locals and the dummies below;
    every other local is tracked. The partition is stored per owner variable:
    the global unknown of [v] holds the classes that have a name of [v] ({!G});
    [#unknown] has no unknown and connects nothing. The [havoc] flag and the
    flag of each thread function are unknowns of their own. *)

open GoblintCil

module V = Basetype.Variables
module Path = MusteqDomain.F

(** Owner dummies created by the analysis: globals of type [void]. [Arg] creates one per thread
    function on first use and keeps it in its table. *)
module Dummy =
struct
  (** [#unknown]: whatever is not tracked. *)
  let unknown = RichVarinfo.single ~name:"#unknown" ~typ:voidType

  (** [#threadret]: what thread results point to. *)
  let threadret = RichVarinfo.single ~name:"#threadret" ~typ:voidType

  module Arg = RichVarinfo.Make (struct
      include CilType.Varinfo
      let name_varinfo f = f.vname ^ "#arg"
      let typ _ = voidType
    end)

  (* The [vid]s of the varinfos of [Arg]. *)
  let arg_vids: (int, unit) Hashtbl.t = Hashtbl.create 113

  (** [f#arg]: what the argument of thread function [f] points to; one varinfo per [f]. *)
  let arg (f: varinfo) =
    let v = Arg.to_varinfo f in
    Hashtbl.replace arg_vids v.vid ();
    v

  (** Restore the varinfos of [Arg] (see {!RichVarinfo.VarinfoMap.unmarshal}). *)
  let unmarshal m =
    Arg.unmarshal m;
    Hashtbl.reset arg_vids;
    List.iter (fun (_, v) -> Hashtbl.replace arg_vids v.vid ()) (Arg.bindings ())

  (** True exactly for the dummies. *)
  let is_dummy (v: varinfo) =
    V.equal v (unknown ()) || V.equal v (threadret ()) || Hashtbl.mem arg_vids v.vid
end

(** A name [(v, π)]: sub-object [π] of owner [v] and everything below it. *)
module Name =
struct
  include MusteqDomain.VF

  (* An index is stable if it reads only tracked variables, directly, and constants. *)
  let rec stable_index tracked = function
    | Const _ | SizeOf _ | SizeOfE _ | SizeOfStr _ | AlignOf _ | AlignOfE _ -> true
    | Lval (Var x, NoOffset) -> tracked x
    | UnOp (_, e, _) | CastE (_, _, e) -> stable_index tracked e
    | BinOp (_, a, b, _) -> stable_index tracked a && stable_index tracked b
    | _ -> false

  let rec cut_unstable tracked: offset -> Path.t = function
    | NoOffset -> `NoOffset
    | Field (f, o) when f.fcomp.cstruct -> `Field (f, cut_unstable tracked o)
    | Field _ -> `NoOffset
    | Index (e, o) when stable_index tracked e -> `Index (e, cut_unstable tracked o)
    | Index _ -> `NoOffset

  let rec drop_after_last_index: Path.t -> Path.t = function
    | `NoOffset -> `NoOffset
    | `Index (e, o) -> `Index (e, drop_after_last_index o)
    | `Field (f, o) -> (match drop_after_last_index o with `NoOffset -> `NoOffset | o -> `Field (f, o))

  (** Canonical name of [v] at CIL offset [o]: cut before a union member and before an index
      that reads anything but variables satisfying [tracked] and constants, then after the last index. *)
  let of_offset ~(tracked: varinfo -> bool) (v: varinfo) (o: offset): t =
    let p = cut_unstable tracked o in
    (v, if Path.contains_index p then drop_after_last_index p else p)

  (** The whole variable [v]. *)
  let of_var v: t = (v, `NoOffset)

  let rec overlap_path p1 p2 = match p1, p2 with
    | `NoOffset, _ | _, `NoOffset -> true
    | `Field (f, o1), `Field (g, o2) -> CilType.Fieldinfo.equal f g && overlap_path o1 o2
    | `Index (_, o1), `Index (_, o2) -> overlap_path o1 o2
    | _ -> true (* shape mismatch: assume overlap *)

  (** May the two sub-objects overlap: same variable, prefix-related paths up to index values. Never raises. *)
  let overlap ((v1, p1): t) ((v2, p2): t) = V.equal v1 v2 && overlap_path p1 p2

  (** [leq n1 n2]: [n2] covers [n1] (same variable, [n2]'s path a prefix of [n1]'s). *)
  let leq = leq

  (** Common prefix of two names of the same variable; indices that differ are cut. *)
  let join ((v, p1): t) ((_, p2): t): t = (v, Path.join p1 p2)

  (** Does the name contain a (symbolic) index? *)
  let is_symbolic ((_, p): t) = Path.contains_index p

  let rec cut_first_index_path: Path.t -> Path.t = function
    | `Index _ | `NoOffset -> `NoOffset
    | `Field (f, o) -> `Field (f, cut_first_index_path o)

  let rec cut_last_index_path: Path.t -> Path.t = function
    | `NoOffset -> `NoOffset
    | `Field (f, o) -> `Field (f, cut_last_index_path o)
    | `Index (e, o) -> if Path.contains_index o then `Index (e, cut_last_index_path o) else `NoOffset

  (** Prefix before the last index (typed pointer arithmetic); unchanged if index-free. *)
  let cut_last_index ((v, p): t): t = (v, cut_last_index_path p)

  (** Prefix before the first index: the index-free name entering the partition. *)
  let cut_first_index ((v, p): t): t = (v, cut_first_index_path p)

  (** The whole variable. *)
  let to_var ((v, _): t): t = (v, `NoOffset)

  (** Cut before every index that mentions [x] ([x] changed arbitrarily). *)
  let kill (x: varinfo) (n: t): t = kill x n

  (** Substitute [e] for [x] in indices ([x] changed invertibly; [e] gives its old value). *)
  let replace (x: varinfo) (e: exp) (n: t): t = replace x e n

  (** Does an index of the name mention [x]? *)
  let mentions (x: varinfo) ((_, p): t) = Path.occurs x p

  (** Cut before every index that mentions one of [xs] (e.g. the callee's locals). *)
  let cut_vars (xs: varinfo list) (n: t): t = List.fold_left (fun n x -> kill x n) n xs

  (** Indices replaced by the unknown index, for access answers and element classes ({!Names.element_class}). *)
  let drop_indices ((v, p): t): t = (v, Offset.Exp.top_indices p)

  (** [element_like m n], for overlapping [m] and [n]: [n] cut to the length of [m], with the indices of [n]; [n] if it is
      not longer. *)
  let element_like ((_, pm): t) ((v, p): t): t =
    let rec cut pm p = match pm, p with
      | `Field (_, m), `Field (f, o) -> `Field (f, cut m o)
      | `Index (_, m), `Index (e, o) -> `Index (e, cut m o)
      | _ -> `NoOffset
    in
    (v, cut pm p)

  let typsig_equal (s1: typsig) (s2: typsig) = Stdlib.compare s1 s2 = 0

  (** Equal types up to attributes and typedefs. *)
  let same_type t1 t2 =
    let sg t = typeSigWithAttrs (fun _ -> []) t in
    typsig_equal (sg t1) (sg t2)

  (** The type of the memory a name denotes; of the whole variable if the path has none. *)
  let type_of ((v, p): t): typ = try Path.type_of ~base:v.vtype p with Offset.Type_of_error _ -> v.vtype

  let rec contains_type t typ =
    same_type t typ ||
    match unrollType t with
    | TArray (et, _, _) -> contains_type et typ
    | TComp (ci, _) -> List.exists (fun f -> contains_type f.ftype typ) ci.cfields
    | _ -> false

  let rec prefixes: Path.t -> Path.t list = function
    | `NoOffset -> [`NoOffset]
    | `Field (f, o) -> `NoOffset :: List.map (fun q -> `Field (f, q)) (prefixes o)
    | `Index (e, o) -> `NoOffset :: List.map (fun q -> `Index (e, q)) (prefixes o)

  (** May a name with a further index lie below this one? True if the sub-object has an array inside (outside of unions,
      before which every name is cut). If not, every canonical name below this one is this one. *)
  let has_index_below (n: t) =
    let rec has_array t = match unrollType t with
      | TArray _ -> true
      | TComp (ci, _) -> ci.cstruct && List.exists (fun f -> has_array f.ftype) ci.cfields
      | _ -> false
    in
    has_array (type_of n)

  (** Does the variable of the name have a sub-object of type [typ] anywhere (fields, array elements,
      nested, the whole variable; up to attributes and typedefs)? *)
  let var_contains_type ~(typ: typ) ((v, _): t) = contains_type v.vtype typ

  (** The name reached through a pointer of type [typ *]: the longest prefix whose sub-object has type
      [typ] (up to attributes and typedefs); if none, the variable for a character or void [typ], else the
      name itself, by item 5 of docs/user-guide/assumptions.md (a variable is accessed through [typ *] only
      where it has a sub-object of type [typ]). A name without a path, and a dummy, stay. *)
  let deref ~(typ: typ) ((v, p) as n: t): t =
    match p with
    | `NoOffset -> n
    | _ when Dummy.is_dummy v -> n
    | _ ->
      let type_at o = try Some (Path.type_of ~base:v.vtype o) with Offset.Type_of_error _ -> None in
      let ok o = match type_at o with Some t -> same_type t typ | None -> false in
      match List.find_opt ok (List.rev (prefixes p)) with
      | Some q -> (v, q)
      | None when isVoidType typ || Cilfacade.isCharType typ -> to_var n
      | None -> n
end

module Bullet = Printable.UnitConf (struct let name = "•" end)

(** Element of a name set: a name or [•]. *)
module Elt =
struct
  include Printable.EitherConf (struct include Printable.DefaultConf let expand1 = false let expand2 = false end) (Name) (Bullet)

  let overlap a b = match a, b with
    | `Left a, `Left b -> Name.overlap a b
    | `Right (), `Right () -> true
    | _ -> false

  let leq a b = match a, b with
    | `Left a, `Left b -> Name.leq a b
    | `Right (), `Right () -> true
    | _ -> false

  (* only for overlapping elements *)
  let join a b = match a, b with
    | `Left a, `Left b -> `Left (Name.join a b)
    | _ -> a
end

(** Name sets with [•]; no two elements overlap. *)
module Names =
struct
  include SetDomain.Make (Elt)
  let name () = "names"
  let add_raw = add

  (** Add an element, joining it with every element it overlaps (to a fixpoint). *)
  let rec add e s =
    if mem e s then s (* it overlaps no other element *)
    else if not (exists (Elt.overlap e) s) then add_raw e s
    else
      let (ov, rest) = partition (Elt.overlap e) s in
      add (fold Elt.join ov e) rest

  (** Least normalized upper bound. *)
  let join s1 s2 = if equal s1 s2 then s1 else fold add s2 s1
  let widen = join
  let narrow x _ = x

  (** Every element of [s1] is covered by an element of [s2]. *)
  let leq s1 s2 = for_all (fun e1 -> exists (Elt.leq e1) s2) s1

  (** Greatest normalized lower bound: the elements of either set covered by an element of the other
      ([•] only if both have it). *)
  let meet s1 s2 =
    let below s s' = filter (fun e -> exists (Elt.leq e) s') s in
    fold add (below s2 s1) (below s1 s2)

  (** Map over elements, renormalizing. *)
  let map f s = fold (fun e acc -> add (f e) acc) s (empty ())
  let of_list l = List.fold_left (fun acc e -> add e acc) (empty ()) l

  let bullet: Elt.t = `Right ()
  let of_name n = singleton (`Left n)

  (** [{•}]. *)
  let fresh () = singleton bullet
  let is_fresh s = equal s (fresh ())
  let has_bullet s = mem bullet s
  let remove_bullet s = remove bullet s

  (** Map over the names, keeping [•]. *)
  let map_names f = map (function `Left n -> `Left (f n) | b -> b)
  let names s = fold (fun e acc -> match e with `Left n -> n :: acc | `Right () -> acc) s []

  (** Exactly one name, and it is symbolic: a set of names of one element. *)
  let one_symbolic s = match elements s with [`Left n] when Name.is_symbolic n -> Some n | _ -> None

  (** The class [{a[?]}] of one element [a[i]] stands for the classes [{a[e]}] of all [e]: it connects the names below
      an element with each other but not two elements. [None] if no other name lies below the element. *)
  let element_class n = if Name.has_index_below n then Some (of_name (Name.drop_indices n)) else None

  (** What class [c] adds to a set with the name [n] that overlaps it: for the class of an element, that of [n]. *)
  let instance n c = match one_symbolic c with
    | Some m -> of_name (Name.element_like m n)
    | None -> c

  (** Replace [•] by [o]; unchanged if [•] is absent. *)
  let promote o s = if has_bullet s then join (remove_bullet s) o else s

  (** Some name has an index that mentions [x]. *)
  let mentions x = exists (function `Left n -> Name.mentions x n | `Right () -> false)

  (** Cut every index that mentions one of [xs]. *)
  let cut_vars xs = map_names (Name.cut_vars xs)
  let kill x = map_names (Name.kill x)
  let replace x e = map_names (Name.replace x e)

  (** Some element of [s1] overlaps some element of [s2]. *)
  let overlaps s1 s2 = exists (fun e -> exists (Elt.overlap e) s2) s1
end

(** Partition of name sets; distinct classes never overlap. The names are index-free, except that a class may be one name
    with unknown indices ({!Names.element_class}). *)
module Part =
struct
  include SetDomain.Make (Names)
  let name () = "partition"
  let add_raw = add

  (** Add a class, merging every class that overlaps one of its elements (to a fixpoint). *)
  let rec add c p =
    if Names.is_empty c then p else
      let (ov, rest) = partition (Names.overlaps c) p in
      if is_empty ov then add_raw c rest else add (fold Names.join ov c) rest

  let join p1 p2 = if equal p1 p2 then p1 else fold add p2 p1
  let widen = join
  let narrow x _ = x

  (** Every class of [p1] is covered by a class of [p2]. *)
  let leq p1 p2 = for_all (fun c1 -> exists (Names.leq c1) p2) p1

  (** Greatest lower bound: the non-empty meets of a class of [p1] with a class of [p2]. *)
  let meet p1 p2 = fold (fun c1 acc -> fold (fun c2 acc -> add (Names.meet c1 c2) acc) p2 acc) p1 (empty ())
end

(** Value of a global unknown: [Part] for the unknown of an owner variable, [MayBool] for the [havoc]
    flag and for the flag saying whether a function is started as a thread. *)
module G =
struct
  include Lattice.Lift2Conf (struct include Printable.DefaultConf let expand1 = false let expand2 = false end) (Part) (BoolDomain.MayBool)
  let name () = "region global"

  let part: t -> Part.t = function
    | `Bot -> Part.empty ()
    | `Lifted1 p -> p
    | _ -> failwith "RegionDomain.G.part"

  let flag: t -> bool = function
    | `Bot -> false
    | `Lifted2 b -> b
    | _ -> failwith "RegionDomain.G.flag"

  let of_part p: t = `Lifted1 p
  let of_flag b: t = `Lifted2 b
end

(** What the analysis reads from the global unknowns: [find v], the classes that have a name of owner
    [v]; [havoc ()], the [havoc] flag. Each call reads the unknown, so the solver records the dependency. *)
type lookup = {
  find: varinfo -> Part.t;
  havoc: unit -> bool;
}

let is_unknown v = V.equal v (Dummy.unknown ())

(** The owner variables of the names of class [c] other than [#unknown], each once: the unknowns [c] is
    contributed to. *)
let owners (c: Names.t): varinfo list =
  Names.fold (fun e acc -> match e with
      | `Left (v, _) when not (is_unknown v) && not (List.exists (V.equal v) acc) -> v :: acc
      | _ -> acc) c []

(** [closure find s]: to a fixpoint, each name [(v, π)] of [s] with [v] not [#unknown] joined with the
    classes of [find v] that overlap it ({!Names.instance}); [•] and names overlapping no class kept. [#unknown] is
    never looked up: a closure holding it is top whatever else it holds. *)
let closure (find: varinfo -> Part.t) (s: Names.t): Names.t =
  (* The classes of each owner reached that are not joined yet. The class of an element stays, because what it adds depends
     on the name. *)
  let pending = Hashtbl.create 17 in
  let classes v = match Hashtbl.find_opt pending v.vid with
    | Some cs -> cs
    | None -> Part.elements (find v)
  in
  (* The classes joined already. A set only grows, so joining one of them again changes nothing. *)
  let joined = ref [] in
  let join c acc =
    if List.exists (fun c' -> c == c' || Names.equal c c') !joined then acc
    else (joined := c :: !joined; Names.join c acc)
  in
  let visit e acc = match e with
    | `Left ((v, _) as n) when not (is_unknown v) ->
      let (now, later) = List.partition (fun c -> Names.mem e c || Names.exists (Elt.overlap e) c) (classes v) in
      let (elements, now) = List.partition (fun c -> Option.is_some (Names.one_symbolic c)) now in
      Hashtbl.replace pending v.vid (elements @ later);
      List.fold_left (fun acc c -> Names.join (Names.instance n c) acc) (List.fold_left (fun acc c -> join c acc) acc now) elements
    | _ -> acc
  in
  (* [visited]: the names that have been visited; the result of a visit depends only on the name. *)
  let rec fix visited s =
    let s' = Names.fold (fun e acc -> if Names.mem e visited then acc else visit e acc) s s in
    if s' == s || Names.equal s s' then s else fix s s'
  in
  fix (Names.empty ()) s

(** The local state: tracked variables to name sets, [ret], [fresh_in]. It is also the context. *)
module D =
struct
  module M = MapDomain.MapBot (V) (Names)
  include Lattice.Prod3 (M) (Names) (Names)
  let name () = "region local"

  (** The state with [vars], [ret] and [fresh_in]. *)
  let make ~vars ~ret ~fresh_in = ((vars, ret, fresh_in): t)

  (** Names held by tracked [x]; empty if unbound. *)
  let find x ((m, _, _): t) = M.find x m
  let set x s ((m, r, f): t): t = (M.add x s m, r, f)
  let ret ((_, r, _): t) = r
  let fresh_in ((_, _, f): t) = f
  let set_ret r ((m, _, f): t): t = (m, r, f)
  let set_fresh_in f ((m, r, _): t): t = (m, r, f)

  (** Entry state: nothing bound, [fresh_in = {•}]. *)
  let entry (): t = make ~vars:(M.empty ()) ~ret:(Names.empty ()) ~fresh_in:(Names.fresh ())

  (** Apply [f] to every set: variables, [ret] and [fresh_in]. *)
  let map_sets f ((m, r, fi): t): t = (M.map f m, f r, f fi)

  (** Some set has an index that mentions [x]. *)
  let mentions x ((m, r, fi): t) = M.exists (fun _ s -> Names.mentions x s) m || Names.mentions x r || Names.mentions x fi

  (** Tracked scalar [x] changed arbitrarily: cut every index mentioning it. *)
  let kill x d = if mentions x d then map_sets (Names.kill x) d else d

  (** Tracked scalar [x] assigned [rval]: [x = x ± c] rewrites indices, [x = x] keeps, anything else kills. For a
      floating-point [x] the sum is rounded and [x ∓ c] need not be the old value. *)
  let index_assigned x rval d =
    match rval with
    | _ when not (mentions x d) -> d
    | Lval (Var y, NoOffset) when V.equal x y -> d
    | BinOp ((PlusA | MinusA) as op, Lval (Var y, NoOffset), (Const _ as c), t) when V.equal x y && isIntegralType x.vtype ->
      let inv = match op with PlusA -> MinusA | _ -> PlusA in
      map_sets (Names.replace x (BinOp (inv, Lval (Var y, NoOffset), c, t))) d
    | _ -> kill x d

  (** Replace [•] by [o] in every set holding it. *)
  let promote o = map_sets (Names.promote o)
end

(** The promotion of [•] that linking [s] performs: [Some s⁻] if [s] has [•] and [s⁻], [s] without [•],
    is not empty; [None] otherwise. *)
let promotion (s: Names.t): Names.t option =
  let o = Names.remove_bullet s in
  if Names.has_bullet s && not (Names.is_empty o) then Some o else None

(** [link d s]: connect the names of [s]. With [s⁻] = [s] without [•]: nothing if
    [s⁻] is empty; otherwise [•] is promoted to [s⁻] in [d] ({!promotion}), and a class is returned, to be contributed to
    the unknown of each of its {!owners}: [s⁻] cut before the first index, or if [s⁻] is one symbolic name its
    {!Names.element_class}. The latter is needed because a set has only the common prefix [a[i]] of the linked names
    [a[i].f[0]] and [a[i]]: [a[i].f[0]] and [a[i].g[0]] may meet through [a[i]]. *)
let link (d: D.t) (s: Names.t): Names.t option * D.t =
  let o = Names.remove_bullet s in
  if Names.is_empty o then (None, d) else
    let d = match promotion s with Some p -> D.promote p d | None -> d in
    match Names.one_symbolic o with
    | Some n -> (Names.element_class n, d)
    | None -> (Some (Names.map_names Name.cut_first_index o), d)

(** [cut_closed l cut s]: the names a pointer with names [s] may point into after [cut] moves it within
    its target: [cut] applied to [s] and to those names of the closure of [s] that [cut] changes. *)
let cut_closed (l: lookup) (cut: Name.t -> Name.t) (s: Names.t): Names.t =
  if not (Names.exists (function `Left _ -> true | `Right () -> false) s) then s else
    let changed = Names.filter (function `Left n -> not (Name.equal (cut n) n) | `Right () -> false) (closure l.find s) in
    Names.join (Names.map_names cut s) (Names.map_names cut changed)

(** [deref l ~typ s]: names of the memory reached through a pointer of type [typ *] with names [s]:
    {!Name.deref} applied through {!cut_closed}. *)
let deref (l: lookup) ~(typ: typ) (s: Names.t): Names.t = cut_closed l (Name.deref ~typ) s

(** Combine: if the callee's [fresh_in] is not [{•}], [•] in every caller set becomes the callee's [fresh_in]. *)
let promote_from_callee ~(callee_fresh_in: Names.t) (d: D.t): D.t =
  if Names.is_fresh callee_fresh_in then d else D.promote callee_fresh_in d

let private_closed c =
  Names.for_all (function `Left (v, _) -> not v.vglob | `Right () -> true) c

(** Is the memory behind the closed set [c] reachable only from the running thread? True if all variables of [c], and all
    variables connected with any part of these, to a fixpoint, are local. A variable is private as a whole or not at all:
    from the address of one member another thread gets to the other members ([container_of]). *)
let confined l c =
  let vars = Names.map_names Name.to_var in
  let rec all_local s =
    private_closed s && (let s' = vars (closure l.find s) in Names.equal s s' || all_local s')
  in
  all_local (vars c)

(* [havoc] is read only when the answer depends on it. *)
let top_closed l c =
  Names.mem (`Left (Name.of_var (Dummy.unknown ()))) c ||
  (not (Names.is_fresh c) && not (confined l c) && l.havoc ())

(** Every name in the closure of [s] has a local variable; false without lookup if [s] has a name of a
    global (the dummies are global). Other members of the variables may be shared, so this is not enough for the answer
    {!Answer.Fresh} (see {!confined}). The analysis uses it only to give more names to private memory that is used for
    pointers and for numbers, and more names only connect more. *)
let is_private l s = private_closed s && private_closed (closure l.find s)

(** The closure of [s] contains [#unknown], or [havoc] is set and the closure is neither [{•}] nor {!confined}. *)
let is_top l s = top_closed l (closure l.find s)

(** Answer of region for one access. *)
module Answer =
struct
  type t = Fresh | Known of Names.t | NoOpinion [@@deriving eq, ord, hash]
  let show = function
    | Fresh -> "fresh"
    | Known s -> Names.show s
    | NoOpinion -> "no region"
  include Printable.StdLeaf
  include Printable.SimpleShow (struct type nonrec t = t let show = show end)
  let name () = "region"

  (** False if either access is fresh or both are known with no overlapping pair of names. *)
  let may_race a b = match a, b with
    | Fresh, _ | _, Fresh -> false
    | Known x, Known y -> Names.overlaps x y
    | _ -> true

  let should_print = function Known _ -> true | _ -> false
end

(** Classify an access through an address with names [s]: empty -> no opinion; closure [{•}] or {!confined} ->
    fresh; top -> no opinion; else known, the closure without [•] and with indices dropped. *)
let classify (l: lookup) (s: Names.t): Answer.t =
  let c = closure l.find s in
  if Names.is_empty c then NoOpinion
  else if Names.is_fresh c || confined l c then Fresh
  else if top_closed l c then NoOpinion
  else Known (Names.map_names Name.drop_indices (Names.remove_bullet c))

(** Names for [Queries.Regions]: the closed name with its indices if it is the only one and a name of a global, or [] if
    there are several or the set is empty, fresh, confined or top. The client takes the returned name as the root the
    block hangs off, and with several names (a control-flow join, or a class of connected owners) the root is not known.
    Neither is it with a local variable, because every activation has its own. *)
let regions (l: lookup) (s: Names.t): Name.t list =
  match classify l s with
  | Known _ -> (match Names.names (Names.remove_bullet (closure l.find s)) with [(v, _) as n] when v.vglob -> [n] | _ -> [])
  | _ -> []
