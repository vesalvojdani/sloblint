(** Analysis of disjoint heap regions for dynamically allocated memory ([region]).

    @see <https://doi.org/10.1007/978-3-642-03237-0_13> Seidl, H., Vojdani, V. Region Analysis for Race Detection. *)

open Batteries
open GoblintCil
open Analyses

module RegMap = RegionDomain.RegMap
module RegPart = RegionDomain.RegPart
module Reg = RegionDomain.Reg

module Spec =
struct
  include Analyses.DefaultSpec

  module D = RegMap
  module G = RegPart
  include Analyses.ValueContexts(D)

  module V =
  struct
    include Printable.UnitConf (struct let name = "partitions" end)
    include StdV
  end

  let regions exp part reg : Mval.Exp.t list =
    let ev = Reg.eval_exp exp in
    Reg.related_globals ev (part,reg)

  let is_bullet exp part reg : bool =
    match Reg.eval_exp exp with
    | Some (_,v,_) -> (try RegionDomain.RS.is_single_bullet (RegMap.find v reg) with Not_found -> false)
    | _ -> false

  let get_region man e =
    let regpart = man.global () in
    if is_bullet e regpart man.local then
      None
    else
      Some (regions e regpart man.local)

  (* queries *)
  let query man (type a) (q: a Queries.t): a Queries.result =
    match q with
    | Queries.Regions e ->
      let regpart = man.global () in
      if is_bullet e regpart man.local then Queries.Result.bot q (* TODO: remove bot *) else
        let ls = List.fold_left (Fun.flip Queries.LS.add) (Queries.LS.empty ()) (regions e regpart man.local) in
        ls
    | _ -> Queries.Result.top q

  module Lvals = SetDomain.Make (Mval.Unit)
  module A =
  struct
    (* Whether the access is through a pointer, and the names of its region. *)
    module Names =
    struct
      include Printable.Prod (BoolDomain.Bool) (Lvals)
      let pretty () (_, names) = Lvals.pretty () names
      include Printable.SimplePretty (
        struct
          type nonrec t = t
          let pretty = pretty
        end
        )
    end
    include Printable.Option (Names) (struct let name = "no region" end)
    let name () = "region"

    (** Whether two names may stand for the same memory.
        The name of an access through a pointer is where the pointer is stored, with the offset from there. It may also be an offset in the variable itself,
        to which the pointer points, but not after a pointer: [a.next.f] is not in [a]. *)
    let may_overlap (through_pointer1, (v1, o1)) (through_pointer2, (v2, o2)) =
      let rec after_pointer t (o: Offset.Unit.t) = match unrollType t, o with
        | _, `NoOffset -> false
        | TPtr _, _ -> true
        | TArray (t, _, _), `Index ((), o) -> after_pointer t o
        | _, `Index ((), o) -> after_pointer t o
        | _, `Field (f, o) -> after_pointer f.ftype o
      in
      CilType.Varinfo.equal v1 v2
      && (Access.may_overlap o1 o2 || Access.in_open_end o1 || Access.in_open_end o2)
      && (through_pointer1 = through_pointer2 || not (after_pointer v1.vtype o1) && not (after_pointer v2.vtype o2))

    let may_race r1 r2 = match r1, r2 with
      | None, _
      | _, None -> false
      (* TODO: Should it happen in the first place that RegMap has empty value? Happens in 09-regions/34-escape_rc *)
      | Some (_, r1), _ when Lvals.is_empty r1 -> true
      | _, Some (_, r2) when Lvals.is_empty r2 -> true
      | Some (p1, r1), Some (p2, r2) -> Lvals.exists (fun n1 -> Lvals.exists (fun n2 -> may_overlap (p1, n1) (p2, n2)) r2) r1
    let should_print r = match r with
      | Some (_, r) when Lvals.is_empty r -> false
      | _ -> true
  end
  (** Whether address [e] names the accessed bytes. This is not so if an access of unknown size starts there, as in [memset(&p->f, 0, n)],
      or if a pointer is moved in bytes, as in [((struct s * )(c + 8))->f]. *)
  let has_exact_offset e =
    let rec is_start = function
      | CastE (_, _, e) ->
        begin match stripCasts e with
          | BinOp _ -> false
          | e -> is_start e
        end
      | BinOp (_, e, _, _) ->
        begin match stripCasts e with
          | AddrOf _ -> false
          | _ -> is_start e
        end
      | _ -> true
    in
    match e with
    | AddrOf (Mem e, _) -> is_start e
    | AddrOf (Var _, _) -> true
    | _ -> false

  let access man (a: Queries.access) =
    match a with
    | Point ->
      Some (false, Lvals.empty ())
    | Memory {exp = e; _} ->
      (* TODO: remove regions that cannot be reached from the var*)
      (* forget specific indices *)
      (* TODO: If indices are topped, could they not be collected in the first place? *)
      let through_pointer = match Reg.eval_exp e with
        | Some (through_pointer, _, _) -> through_pointer
        | None -> true
      in
      (* A pointer to a member may have been cast to a larger type. *)
      let size t = Option.bind t PreValueDomain.PointerArith.size_of in
      let width = size (Access.access_type e) in
      let rec last_type t = function
        | `NoOffset -> t
        | `Field (f, o) -> last_type (Some f.ftype) o
        | `Index ((), o) -> last_type (Option.bind t PreValueDomain.PointerArith.elem_typ) o
      in
      let name (v, o) =
        let o = Offset.Unit.of_offs o in
        match width, size (last_type (Some v.vtype) o) with
        | _, _ when not (has_exact_offset e) -> (v, `NoOffset)
        | Some width, Some size when Z.gt width size -> (v, `NoOffset)
        | _, _ -> (v, o)
      in
      get_region man e
      |> Option.map (fun names -> (through_pointer, Lvals.of_list (List.map name names)))

  (* transfer functions *)
  let assign man (lval:lval) (rval:exp) : D.t =
    let reg = man.local in
    let old_regpart = man.global () in
    let regpart, reg = Reg.assign lval rval (old_regpart, reg) in
    man.sideg () regpart;
    reg

  let branch man (exp:exp) (tv:bool) : D.t =
    man.local

  let body man (f:fundec) : D.t =
    man.local

  let return man (exp:exp option) (f:fundec) : D.t =
    let locals = f.sformals @ f.slocals in
    let reg = man.local in
    let old_regpart = man.global () in
    let regpart, reg = match exp with
      | Some exp ->
        Reg.assign (ReturnUtil.return_lval ()) exp (old_regpart, reg)
      | None -> (old_regpart, reg)
    in
    let regpart, reg = Reg.kill_vars locals (Reg.remove_vars locals (regpart, reg)) in
    man.sideg () regpart;
    reg


  let enter man (lval: lval option) fexp (fundec:fundec) (args:exp list) : (D.t * D.t) list =
    let rec fold_right2 f xs ys r =
      match xs, ys with
      | x::xs, y::ys -> f x y (fold_right2 f xs ys r)
      | _ -> r
    in
    let reg = man.local in
    let f x r reg = Reg.assign (var x) r reg in
    let old_regpart = man.global () in
    let regpart, reg = fold_right2 f fundec.sformals args (old_regpart,reg) in
    man.sideg () regpart;
    [man.local, reg]

  let combine_env man lval fexp f args fc au f_ask =
    man.local

  let combine_assign man (lval:lval option) fexp (f:fundec) (args:exp list) fc (au:D.t) (f_ask: Queries.ask) : D.t =
    let reg = au in
    let old_regpart = man.global () in
    let regpart, reg = match lval with
      | None -> (old_regpart, reg)
      | Some lval -> Reg.assign lval (AddrOf (ReturnUtil.return_lval ())) (old_regpart, reg)
    in
    let regpart, reg = Reg.remove_vars [ReturnUtil.return_varinfo ()] (regpart, reg) in
    man.sideg () regpart;
    reg

  let special man (lval: lval option) (f:varinfo) (arglist:exp list) : D.t =
    let desc = LibraryFunctions.find f in
    match desc.special arglist with
    | Malloc _ | Calloc _ | Realloc _ | Alloca _ -> begin
        match lval with
        | Some lv ->
          let reg = man.local in
          let old_regpart = man.global () in
          (* TODO: should realloc use arg region if failed/in-place? *)
          let regpart, reg = Reg.assign_bullet lv (old_regpart, reg) in
          man.sideg () regpart;
          reg
        | _ -> man.local
      end
    | _ ->
      man.local

  let startstate v =
    RegMap.bot ()

  let threadenter man ~multiple lval f args =
    [RegMap.bot ()]
  let threadspawn man ~multiple lval f args fman =
    let reg = man.local in
    let old_regpart = man.global () in
    let regpart, reg = List.fold_right Reg.assign_escape args (old_regpart, reg) in
    man.sideg () regpart;
    reg

  let exitstate v = RegMap.bot ()

  let name () = "region"
end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
