(** Data race analysis ([race]). *)

open GoblintCil
open Analyses

(** Data race analysis with tries for offsets and type-based memory locations for open code.

    Accesses are to memory locations ({{!Access.Memo} memos}) which consist of a root and offset.
    {{!Access.MemoRoot} Root} can be:
    + variable, if access is to known global variable or alloc-variable;
    + type, if access is to unknown pointer.

    Accesses are (now) collected to sets for each corresponding memo,
    after points-to sets are resolved, during postsolving.

    Race checking is performed per-memo,
    except must additionally account for accesses to other memos (see diagram below):
    + access to [s.f] can race with access to a prefix like [s], which writes an entire struct at once;
    + access to [u.f] can race with access to a member [u.g] of the same union, or to an adjacent bit-field, if their bits overlap;
    + access to [s.f] can race with type-based access like [(struct S).f];
    + access to [(struct S).f] can race with type-based access to a suffix like [(int)].
    + access to [(struct T).s.f] can race with type-based access like [(struct S)], which is a combination of the above;
    + access to an allocated block can race with every type-based access, because the block has no declared type;
    + with [ana.race.different-types], type-based accesses with different roots can race, because both may be to one block,
      and access to a variable whose address is taken can race with type-based access like [(char)] or at a type that its type does not contain.
      Otherwise these are assumed not to race.

    These are accounted for lazily (unlike in the past).

    Prefixes (a.k.a. inner distribution) are handled using a trie data structure enriched with lattice properties.
    Race checking visits a node before its children, and checks it against the nodes before it that overlap with it ({!Access.may_overlap}).
    These are its ancestors, members of a union that share bits with it, and bit-fields in the same memory location.
    The descriptions below call all of these prefixes.

    Type suffixes (a.k.a. outer distribution) are handled by computing successive immediate type suffixes transitively
    and accessing corresponding offsets from corresponding root tries in the global invariant.

    Type suffix prefixes (for the combination of the two) are the type suffixes of these nodes.

    Race checking happens at each trie node with the above three access sets at hand using {!Access.group_may_race}.
    All necessary combinations between the four classes are handled, but unnecessary repeated work is carefully avoided.
    E.g. accesses which are pairwise checked at some prefix are not re-checked pairwise at a node.
    Thus, races (with prefixes or type suffixes) are reported for most precise memos with actual accesses:
    at the longest prefix and longest type suffix.

    Additionally, accesses between prefix and type suffix intersecting at a node are checked.
    These races are reported at the unique memo at the intersection of the prefix and the type suffix.
    This requires an implementation hack to still eagerly do outer distribution, but only of empty access sets.
    It ensures that corresponding trie nodes exist for traversal later. *)

(** Given C declarations:
    {@c[
    struct S {
      int f;
    };

    struct T {
      struct S s;
    };

    struct T t;
    ]}

    Example structure of related memos for race checking:
    {v
     (int)   (S)     (T)
        \   /   \   /   \
          f       s       t
            \   /   \   /
              f       s
                \   /
                  f
    v}
    where:
    - [(int)] is a type-based memo root for the primitive [int] type;
    - [(S)] and [(T)] are short for [(struct S)] and [(struct T)], which are type-based memo roots;
    - prefix relations are indicated by [/], so access paths run diagonally from top-right to bottom-left;
    - type suffix relations are indicated by [\ ].

    All same-node races:
    - Race between [t.s.f] and [t.s.f] is checked/reported at [t.s.f].
    - Race between [t.s] and [t.s] is checked/reported at [t.s].
    - Race between [t] and [t] is checked/reported at [t].
    - Race between [(T).s.f] and [(T).s.f] is checked/reported at [(T).s.f].
    - Race between [(T).s] and [(T).s] is checked/reported at [(T).s].
    - Race between [(T)] and [(T)] is checked/reported at [(T)].
    - Race between [(S).f] and [(S).f] is checked/reported at [(S).f].
    - Race between [(S)] and [(S)] is checked/reported at [(S)].
    - Race between [(int)] and [(int)] is checked/reported at [(int)].

    All prefix races:
    - Race between [t.s.f] and [t.s] is checked/reported at [t.s.f].
    - Race between [t.s.f] and [t] is checked/reported at [t.s.f].
    - Race between [t.s] and [t] is checked/reported at [t.s].
    - Race between [(T).s.f] and [(T).s] is checked/reported at [(T).s.f].
    - Race between [(T).s.f] and [(T)] is checked/reported at [(T).s.f].
    - Race between [(T).s] and [(T)] is checked/reported at [(T).s].
    - Race between [(S).f] and [(S)] is checked/reported at [(S).f].

    All type suffix races:
    - Race between [t.s.f] and [(T).s.f] is checked/reported at [t.s.f].
    - Race between [t.s.f] and [(S).f] is checked/reported at [t.s.f].
    - Race between [t.s.f] and [(int)] is checked/reported at [t.s.f].
    - Race between [(T).s.f] and [(S).f] is checked/reported at [(T).s.f].
    - Race between [(T).s.f] and [(int)] is checked/reported at [(T).s.f].
    - Race between [(S).f] and [(int)] is checked/reported at [(S).f].
    - Race between [t.s] and [(T).s] is checked/reported at [t.s].
    - Race between [t.s] and [(S)] is checked/reported at [t.s].
    - Race between [(T).s] and [(S)] is checked/reported at [(T).s].
    - Race between [t] and [(T)] is checked/reported at [t].

    All type suffix prefix races:
    - Race between [t.s.f] and [(T).s] is checked/reported at [t.s.f].
    - Race between [t.s.f] and [(T)] is checked/reported at [t.s.f].
    - Race between [t.s.f] and [(S)] is checked/reported at [t.s.f].
    - Race between [(T).s.f] and [(S)] is checked/reported at [(T).s.f].
    - Race between [t.s] and [(T)] is checked/reported at [t.s].

    All prefix-type suffix races:
    - Race between [t.s] and [(T).s.f] is checked/reported at [t.s.f].
    - Race between [t.s] and [(S).f] is checked/reported at [t.s.f].
    - Race between [t.s] and [(int)] is checked/reported at [t.s.f].
    - Race between [t] and [(T).s.f] is checked/reported at [t.s.f].
    - Race between [t] and [(S).f] is checked/reported at [t.s.f].
    - Race between [t] and [(int)] is checked/reported at [t.s.f].
    - Race between [t] and [(T).s] is checked/reported at [t.s].
    - Race between [t] and [(S)] is checked/reported at [t.s].
    - Race between [(T).s] and [(S).f] is checked/reported at [(T).s.f].
    - Race between [(T).s] and [(int)] is checked/reported at [(T).s.f].
    - Race between [(T)] and [(S).f] is checked/reported at [(T).s.f].
    - Race between [(T)] and [(int)] is checked/reported at [(T).s.f].
    - Race between [(T)] and [(S)] is checked/reported at [(T).s].
    - Race between [(S)] and [(int)] is checked/reported at [(S).f]. *)


(** Data race analyzer without base --- this is the new standard *)
module Spec =
struct
  include UnitAnalysis.Spec

  let name () = "race"

  (* Three global invariants:
     1. memoroot -> (offset --trie--> accesses)  --  used for warnings
     2. varinfo -> set of memo  --  used for IterSysVars Global
     3. () -> set of type-based memo with accesses  --  used for memory that they may reach at any type *)

  module V =
  struct
    include Printable.Either3 (Access.MemoRoot) (CilType.Varinfo) (Printable.UnitConf (struct let name = "type memos" end))
    let name () = "race"
    let access x = `Left x
    let vars x = `Middle x
    let type_memos = `Right ()
    let is_write_only _ = true
  end

  module MemoSet = SetDomain.Make (Access.Memo)

  module OneOffset =
  struct
    include Printable.StdLeaf
    type t =
      | Field of CilType.Fieldinfo.t
      | Index
    [@@deriving eq, ord, hash, to_yojson]

    let name () = "oneoffset"

    let show = function
      | Field f -> CilType.Fieldinfo.show f
      | Index -> "?"

    include Printable.SimpleShow (struct
        type nonrec t = t
        let show = show
      end)

    let to_offset : t -> Offset.Unit.t = function
      | Field f -> `Field (f, `NoOffset)
      | Index -> `Index ((), `NoOffset)
  end

  module OffsetTrie =
  struct
    (* LiftBot such that add_distribute_outer can side-effect empty set to indicate
       all offsets that exist for prefix-type_suffix race checking.
       Otherwise, there are no trie nodes to traverse to where this check must happen. *)
    include TrieDomain.Make (OneOffset) (Lattice.LiftBot (Access.AS))

    let rec find (offset : Offset.Unit.t) ((accs, children) : t) : value =
      match offset with
      | `NoOffset -> accs
      | `Field (f, offset') -> find offset' (ChildMap.find (Field f) children)
      | `Index ((), offset') -> find offset' (ChildMap.find Index children)

    let rec singleton (offset : Offset.Unit.t) (value : value) : t =
      match offset with
      | `NoOffset -> (value, ChildMap.empty ())
      | `Field (f, offset') -> (`Bot, ChildMap.singleton (Field f) (singleton offset' value))
      | `Index ((), offset') -> (`Bot, ChildMap.singleton Index (singleton offset' value))
  end

  module G =
  struct
    include Lattice.Lift2Conf (struct include Printable.DefaultConf let expand1 = false let expand2 = false end) (OffsetTrie) (MemoSet)

    let access = function
      | `Bot -> OffsetTrie.bot ()
      | `Lifted1 x -> x
      | _ -> failwith "Race.access"
    let vars = function
      | `Bot -> MemoSet.bot ()
      | `Lifted2 x -> x
      | _ -> failwith "Race.vars"
    let create_access access = `Lifted1 access
    let create_vars vars = `Lifted2 vars
  end

  let safe       = ref 0
  let vulnerable = ref 0
  let unsafe     = ref 0

  let init marshal =
    safe := 0;
    vulnerable := 0;
    unsafe := 0

  let side_vars man memo =
    match memo with
    | (`Var v, _) ->
      if !AnalysisState.should_warn then
        man.sideg (V.vars v) (G.create_vars (MemoSet.singleton memo))
    | _ ->
      ()

  let side_access man acc ((memoroot, offset) as memo) =
    if !AnalysisState.should_warn then (
      man.sideg (V.access memoroot) (G.create_access (OffsetTrie.singleton offset (`Lifted (Access.AS.singleton acc))));
      match memoroot with
      | `Type _ -> man.sideg V.type_memos (G.create_vars (MemoSet.singleton memo))
      | `Var _ -> ()
    );
    side_vars man memo

  (** Side-effect empty access set for prefix-type_suffix race checking. *)
  let side_access_empty man ((memoroot, offset) as memo) =
    if !AnalysisState.should_warn then
      man.sideg (V.access memoroot) (G.create_access (OffsetTrie.singleton offset (`Lifted (Access.AS.empty ()))));
    side_vars man memo

  (** Get immediate type_suffix memo. *)
  let type_suffix_memo ((root, offset) : Access.Memo.t) : Access.Memo.t option =
    (* No need to make ana.race.direct-arithmetic return None here,
       because (int) is empty anyway since Access.add_distribute_outer isn't called. *)
    match root, offset with
    | `Var v, _ -> Some (`Type (Access.type_sig v.vtype), offset) (* global.foo.bar -> (struct S).foo.bar *)
    | _, `NoOffset -> None (* primitive type *)
    | _, `Field (f, offset') -> Some (`Type (Access.type_sig f.ftype), offset') (* (struct S).foo.bar -> (struct T).bar *)
    | `Type (TSArray (ts, _, _)), `Index ((), offset') -> Some (`Type ts, offset') (* (int[])[*] -> int *)
    | _, `Index ((), offset') -> None (* TODO: why indexing on non-array? *)

  let rec find_type_suffix' man ((root, offset) as memo : Access.Memo.t) : Access.AS.t =
    let trie = G.access (man.global (V.access root)) in
    let accs =
      match OffsetTrie.find offset trie with
      | `Lifted accs -> accs
      | `Bot -> Access.AS.empty ()
    in
    let type_suffix = find_type_suffix man memo in
    Access.AS.union accs type_suffix

  (** Find accesses from all type_suffixes transitively. *)
  and find_type_suffix man (memo : Access.Memo.t) : Access.AS.t =
    match type_suffix_memo memo with
    | Some type_suffix_memo -> find_type_suffix' man type_suffix_memo
    | None -> Access.AS.empty ()

  (** Type-based accesses whose root types satisfy [p]. These are the accesses through pointers with unknown targets. *)
  let unknown_accesses man p: Access.AS.t =
    MemoSet.fold (fun (root, offset) acc ->
        match root, OffsetTrie.find offset (G.access (man.global (V.access root))) with
        | `Type ts, `Lifted accs when p ts -> Access.AS.union accs acc
        | _, _ -> acc
      ) (G.vars (man.global V.type_memos)) (Access.AS.empty ())

  let query man (type a) (q: a Queries.t): a Queries.result =
    match q with
    | WarnGlobal g ->
      let g: V.t = Obj.obj g in
      begin match g with
        | `Left g' -> (* accesses *)
          (* Logs.debug "WarnGlobal %a" Access.MemoRoot.pretty g'; *)
          let trie = G.access (man.global g) in
          let is_block = match g' with
            | `Var v -> man.ask (IsAllocVar v)
            | `Type _ -> false
          in
          let has_no_pointer = match g' with (* no access through a pointer can reach this memory *)
            | `Var v -> v.vstorage = Static && not v.vaddrof
            | `Type _ -> false
          in
          (* Accesses through pointers with unknown targets that may reach this memory, although the declared types do not relate their memory locations. *)
          let others = match g' with
            | `Var _ when is_block -> unknown_accesses man (fun _ -> true) (* no declared type *)
            | `Var v when (v.vaddrof || v.vstorage = Extern) && not (Cil.isFunctionType v.vtype) ->
              let is_contained = Access.contained_types v.vtype in
              unknown_accesses man (fun ts -> Access.is_byte_typsig ts || not (is_contained ts)) (* the others are type suffixes *)
            | `Var _ -> Access.AS.empty ()
            | `Type ts -> unknown_accesses man (fun ts' -> CilType.Typsig.compare ts ts' < 0) (* both may reach one block; checked from one side *)
          in
          let is_checked = is_block || GobConfig.get_bool "ana.race.different-types" in
          let accesses = function
            | `Lifted accs -> accs
            | `Bot -> Access.AS.empty ()
          in
          (* All nodes of the trie, with a node before its children. *)
          let rec nodes offset (accs, children) =
            let type_suffix = if is_block (* all in others *) || has_no_pointer then Access.AS.empty () else find_type_suffix man (g', offset) in
            (offset, accesses accs, type_suffix) :: List.concat_map (fun (child_key, child_trie) ->
                nodes (Offset.Unit.add_offset offset (OneOffset.to_offset child_key)) child_trie
              ) (OffsetTrie.ChildMap.bindings children)
          in
          (* Check a node against itself and the overlapping ones before it, which include its ancestors. *)
          let check before ((offset, accs, type_suffix) as node) =
            let overlapping, separate = List.partition (fun (offset', _, _) -> Access.may_overlap offset' offset) before in
            (* Accesses that the offsets separate, although the flexible array member of one object may extend to another object of the same type. *)
            let in_flexible = match g' with
              | `Var _ -> Access.AS.empty () (* see Access.reached_offsets *)
              | `Type _ ->
                List.fold_left (fun acc (offset', accs', _) ->
                    if Access.in_open_end offset || Access.in_open_end offset' then Access.AS.union acc accs' else acc
                  ) (Access.AS.empty ()) separate
            in
            let others = Access.AS.union others in_flexible in
            let prefix = List.fold_left (fun acc (_, accs', _) -> Access.AS.union acc accs') (Access.AS.empty ()) overlapping in
            let type_suffix_prefix = List.fold_left (fun acc (_, _, type_suffix') -> Access.AS.union acc type_suffix') (if is_checked then others else Access.AS.empty ()) overlapping in
            Access.AS.iter (fun acc ->
                if not is_checked && Access.AS.exists (Access.may_race acc) others then
                  Assumptions.add ~loc:(Node acc.node) ~tags:[Category Race] "Accesses through pointers with unknown targets are assumed not to reach memory that is accessed at another type (enable ana.race.different-types to check them)"
              ) accs;
            if not (Access.AS.is_empty accs) || (not (Access.AS.is_empty prefix) && not (Access.AS.is_empty type_suffix)) then (
              let memo = (g', offset) in
              let mem_loc_str = GobPretty.sprint Access.Memo.pretty memo in
              Timing.wrap ~args:[("memory location", `String mem_loc_str)] "race" (Access.warn_global ~safe ~vulnerable ~unsafe {node=accs; prefix; type_suffix; type_suffix_prefix}) memo
            );
            node :: before
          in
          ignore (List.fold_left check [] (nodes `NoOffset trie))
        | `Middle _ (* vars *)
        | `Right _ -> (* type memos *)
          ()
      end
    | IterSysVars (Global g, vf) ->
      MemoSet.iter (fun v ->
          vf (Obj.repr (V.access v))
        ) (G.vars (man.global (V.vars g)))
    | _ -> Queries.Result.top q

  let stripOuterVoidPtrCast = function
    | CastE (_, TPtr (TVoid _, _), e) -> e (* TODO: keep explicit cast? *)
    | e -> e

  let event man e oman =
    match e with
    | Events.Access {exp; ad; kind; atomic; reach} when ThreadFlag.is_currently_multi (Analyses.ask_of_man man) -> (* threadflag query in post-threadspawn man *)
      (* must use original (pre-assign, etc) man queries *)
      let exp =
        match kind with
        | Free -> stripOuterVoidPtrCast exp (* free has implicit cast to void*, which makes all type-based accesses to void even if the pointer actually isn't *)
        | _ -> exp
      in
      let conf = 110 in
      let module AD = Queries.AD in
      let part_access (vo:varinfo option): MCPAccess.A.t =
        (*partitions & locks*)
        Obj.obj (oman.ask (PartAccess (Memory {exp; var_opt=vo; kind})))
      in
      let node = man.prev_node in
      let add_access conf ?block voffs =
        let acc = part_access (Option.map fst voffs) in
        Access.add ~side:(side_access oman {conf; kind; atomic; node; exp; acc}) ~side_empty:(side_access_empty oman) ?block exp voffs;
      in
      let add_access_struct conf ci =
        let acc = part_access None in
        Access.add_one ~side:(side_access oman {conf; kind; atomic; node; exp; acc}) (`Type (TSComp (ci.cstruct, ci.cname, [])), `NoOffset)
      in
      let oask = Analyses.ask_of_man oman in
      (* The following function adds accesses to the lval-set ls
         -- this is the common case if we have a sound points-to set. *)
      let on_ad ad includes_uk =
        let conf = if reach then conf - 20 else conf in
        let conf = if includes_uk then conf - 10 else conf in
        let f addr =
          match addr with
          | AD.Addr.Addr (g,o) when g.vglob || ThreadEscape.has_escaped oask g ->
            add_access conf ~block:(oask.f (IsAllocVar g)) (Some (g, o))
          | UnknownPtr -> add_access conf None
          | _ -> ()
        in
        AD.iter f ad
      in
      begin match ad with
        | ad when not (AD.is_top ad) ->
          (* the case where the points-to set is non top and does not contain unknown values *)
          on_ad ad false
        | ad ->
          (* the case where the points-to set is non top and contains unknown values *)
          let includes_uk = ref false in
          (* now we need to access all fields that might be pointed to: is this correct? *)
          begin match oman.ask (ReachableUkTypes exp) with
            | ts when Queries.TS.is_top ts ->
              includes_uk := true
            | ts ->
              if not (Queries.TS.is_empty ts) then
                includes_uk := true;
              let f t =
                match Cil.unrollType t with
                | TComp (ci, _) ->
                  add_access_struct (conf - 50) ci
                | _ -> ()
              in
              Queries.TS.iter f ts
          end;
          on_ad ad !includes_uk
          (* | _ ->
             add_access (conf - 60) None *) (* TODO: what about this case? *)
      end;
      man.local
    | _ ->
      man.local

  let special man (lvalOpt: lval option) (f:varinfo) (arglist:exp list) : D.t =
    (* perform shallow and deep invalidate according to Library descriptors *)
    let desc = LibraryFunctions.find f in
    if List.mem LibraryDesc.ThreadUnsafe desc.attrs && ThreadFlag.is_currently_multi (Analyses.ask_of_man man) then (
      let exp = Lval (Var f, NoOffset) in
      let conf = 110 in
      let kind = AccessKind.Call in
      let atomic = false in
      let node = man.prev_node in
      let vo = Some f in
      let acc = Obj.obj (man.ask (PartAccess (Memory {exp; var_opt=vo; kind}))) in
      side_access man {conf; kind; atomic; node; exp; acc} ((`Var f), `NoOffset) ;
    );
    man.local

  let finalize () =
    let total = !safe + !unsafe + !vulnerable in
    if total > 0 then (
      M.msg_group Info ~category:Race "Memory locations race summary" [
        (Pretty.dprintf "safe: %d" !safe, None);
        (Pretty.dprintf "vulnerable: %d" !vulnerable, None);
        (Pretty.dprintf "unsafe: %d" !unsafe, None);
        (Pretty.dprintf "total memory locations: %d" total, None);
      ];
    )
end

let _ =
  MCP.register_analysis ~dep:["access"] (module Spec : MCPSpec)
