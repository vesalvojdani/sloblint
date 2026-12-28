(** Events. *)

open GoblintCil
open Pretty

type t =
  | Lock of LockDomain.AddrRW.t
  | Unlock of LockDomain.Addr.t
  | Escape of EscapeDomain.EscapedVars.t
  | EnterMultiThreaded
  | SplitBranch of exp * bool (** Used to simulate old branch-based split. *)
  | AssignSpawnedThread of lval * ThreadIdDomain.Thread.t (** Assign spawned thread's ID to lval. *)
  | SpecialResult of CilType.Lval.t (** Library call has returned with its result in lval. Last event of [special], to handle the result on the post-state. The threads that a call creates are not in this post-state yet, so the framework calls [assign] for their result after [threadspawn]. *)
  | Access of {exp: CilType.Exp.t; ad: Queries.AD.t; kind: AccessKind.t; atomic: bool; reach: bool}
  | Assign of {lval: CilType.Lval.t; exp: CilType.Exp.t} (** Used to simulate old [man.assign]. *)
  | UpdateExpSplit of exp (** Used by expsplit analysis to evaluate [exp] on post-state. *)
  | Assert of exp
  | Unassume of {exp: CilType.Exp.t; tokens: WideningToken.t list}
  | UnassumePrecheck (** Used by unassume analysis to evaluate invariants on post-state. *)
  | Longjmped of {lval: CilType.Lval.t option}
  | EnterOnce of {once_control: CilType.Exp.t; ran:bool} (** Once is transformed into a sequence of: enter_once(o) if(!ran(o)) f() leave_once(o) *)
  | LeaveOnce of {once_control: CilType.Exp.t}

(** Should event be emitted after transfer function raises [Deadcode]? *)
let emit_on_deadcode = function
  | Unlock _ (* Privatization must still publish. *)
  | Escape _ (* Privatization must still handle escapes. *)
  | EnterMultiThreaded (* Privatization must still publish. *)
  | Access _ -> (* Protection and races must still consider access. *)
    true
  | Lock _ (* Doesn't need to publish. *)
  | SplitBranch _ (* only emitted in split, which is never dead. *)
  | AssignSpawnedThread _ (* Happens only after live thread spawn. *)
  | SpecialResult _ (* A call that does not return has no result. *)
  | Assign _
  | UpdateExpSplit _ (* Pointless to split on dead. *)
  | Unassume _ (* Avoid spurious writes. *)
  | UnassumePrecheck
  | Assert _ (* Pointless to refine dead. *)
  | Longjmped _
  | EnterOnce _
  | LeaveOnce _ ->
    false

let pretty () = function
  | Lock m -> dprintf "Lock %a" LockDomain.AddrRW.pretty m
  | Unlock m -> dprintf "Unlock %a" LockDomain.Addr.pretty m
  | Escape escaped -> dprintf "Escape %a" EscapeDomain.EscapedVars.pretty escaped
  | EnterMultiThreaded -> text "EnterMultiThreaded"
  | SplitBranch (exp, tv) -> dprintf "SplitBranch (%a, %B)" d_exp exp tv
  | AssignSpawnedThread (lval, tid) -> dprintf "AssignSpawnedThread (%a, %a)" d_lval lval ThreadIdDomain.Thread.pretty tid
  | SpecialResult lval -> dprintf "SpecialResult %a" CilType.Lval.pretty lval
  | Access {exp; ad; kind; atomic; reach} -> dprintf "Access {exp=%a; ad=%a; kind=%a; atomic=%B; reach=%B}" CilType.Exp.pretty exp Queries.AD.pretty ad AccessKind.pretty kind atomic reach
  | Assign {lval; exp} -> dprintf "Assign {lval=%a, exp=%a}" CilType.Lval.pretty lval CilType.Exp.pretty exp
  | UpdateExpSplit exp -> dprintf "UpdateExpSplit %a" d_exp exp
  | Assert exp -> dprintf "Assert %a" d_exp exp
  | Unassume {exp; tokens} -> dprintf "Unassume {exp=%a; tokens=%a}" d_exp exp (d_list ", " WideningToken.pretty) tokens
  | UnassumePrecheck -> dprintf "UnassumePrecheck"
  | Longjmped {lval} -> dprintf "Longjmped {lval=%a}" (docOpt (CilType.Lval.pretty ())) lval
  | EnterOnce {once_control; ran} -> dprintf "EnterOnce {once_control=%a; ran=%B}" CilType.Exp.pretty once_control ran
  | LeaveOnce {once_control} -> dprintf "LeaveOnce {once_control=%a}" CilType.Exp.pretty once_control
