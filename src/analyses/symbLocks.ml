(** Symbolic lockset analysis for per-element (field or index) locking patterns ([symb_locks]).

    @see <https://doi.org/10.1145/2970276.2970337> Static race detection for device drivers: the Goblint approach. Section 5 and 6. *)

module LF = LibraryFunctions
module Path = SymbLocksDomain.Path
module Lock = SymbLocksDomain.Lock
module VarEq = VarEq.Spec

open GoblintCil
open Analyses

module Spec =
struct
  include Analyses.DefaultSpec

  module D = SymbLocksDomain.Symbolic
  include Analyses.ValueContexts(D)

  let name () = "symb_locks"

  let startstate v = D.top ()
  let threadenter man ~multiple lval f args = [D.top ()]
  let threadspawn man ~multiple lval f args fman = man.local
  let exitstate  v = D.top ()

  let branch man exp tv = man.local
  let body   man f = man.local

  let invalidate may_change st =
    D.filter (fun e -> not (may_change e)) st

  let write man lval = invalidate (VarEq.may_change (Analyses.ask_of_man man) lval) man.local

  let assign man lval rval = write man lval

  let return man exp fundec = invalidate (VarEq.has_own_var fundec) man.local

  let enter man lval fexp f args = [(man.local, invalidate (VarEq.has_own_var f) man.local)]
  let combine_env man lval fexp f args fc au f_ask = au
  let combine_assign man lval fexp f args fc st2 f_ask =
    Option.fold ~none:man.local ~some:(write man) lval

  let event man e oman =
    match e with
    | Events.Longjmped { lval = Some lval } -> write man lval
    | _ -> man.local

  let special man lval f arglist =
    let ask = Analyses.ask_of_man man in
    let st = match (LF.find f).special arglist with
      | Lock { lock; try_ = false; write = true; _ } -> D.add ask lock man.local (* not for other locks, which may have failed or be held by several readers *)
      | Unlock lock -> D.remove ask lock man.local
      | _ -> man.local
    in
    invalidate (VarEq.may_change_by_call ask lval f arglist) st

  module A =
  struct
    include SetDomain.Make (Lock)

    let name () = "symblock"
    let may_race lp lp2 = disjoint lp lp2
    let should_print lp = not (is_empty lp)
  end

  let access man (a: Queries.access) =
    match a with
    | Point
    | Memory {kind = Free; _} (* the block may have more elements than the one that [exp] points to *)
    | Memory {reach = true; _} -> (* the memory may be behind a pointer in the object that [exp] points to *)
      A.empty ()
    | Memory {exp = e; _} ->
      let ask = Analyses.ask_of_man man in
      let equal_paths = List.filter_map Path.of_address (D.equal_exps ask e) in
      (* A library function may access more than the object that its argument points to, for example a whole array. *)
      let from_start = match man.edge with
        | MyCFG.Proc (_, _, args) -> List.exists (CilType.Exp.equal e) args
        | _ -> false
      in
      (* The only cell from which the accessed memory can be reached.
         The region analysis separates the blocks of different array elements, so such a block determines the index of its cell.
         If there are two cells, then it does not: each thread may hold the mutex with the index of the cell that it uses. *)
      let region_paths = match ask.f (Regions e) with
        | ls when not (Queries.LS.is_top ls) && Queries.LS.cardinal ls = 1 ->
          let (v, o) = Queries.LS.choose ls in
          let lval = (Var v, Offset.Exp.to_cil o) in
          begin match Cilfacade.typeOfLval lval with
            | t when not (isPointerType t) -> [] (* The region of a part of a variable is this part, which is not a cell. *)
            | _
            | exception Cilfacade.TypeOfError _ (* with an offset in the block that the cell points to *)
              -> [Path.memory lval []]
          end
        | _ -> []
      in
      let element_paths = if from_start then region_paths else equal_paths @ region_paths in
      let is_unique v = v.vglob && not (ask.f (IsMultiple v)) in
      let must_be_equal = Queries.must_be_equal ask in
      (* Other threads may have changed the expression of a shared lock since it was taken. *)
      D.fold (fun lock acc ->
          if VarEq.is_shared ask lock then
            acc
          else
            match Path.of_address lock with
            | None -> acc
            | Some lock ->
              List.filter_map (fun e -> Lock.in_same_struct ~from_start e lock) equal_paths
              @ List.filter_map (fun e -> Lock.with_same_index ~must_be_equal ~is_unique e lock) element_paths
              |> List.fold_left (fun acc lock -> A.add lock acc) acc
        ) man.local (A.empty ())
end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
