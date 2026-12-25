(** Mutex locking and unlocking analysis ([mutexEvents]).

    Emits {!Events.Lock} and {!Events.Unlock} to other analyses. *)

module M = Messages
module Addr = ValueDomain.Addr
module LF = LibraryFunctions
open GoblintCil
open Analyses
open GobConfig


module Spec: MCPSpec =
struct
  include UnitAnalysis.Spec
  let name () = "mutexEvents"

  (** Addresses of the mutex that is locked or unlocked with argument [exp].
      Locking or unlocking crashes at null and at a member of an object at null.
      Therefore, null is left out if [sem.null-pointer.dereference] is [assume_none].
      It is kept if [exp] is definitely null, because then the actual address is often just not known
      (e.g. if the pointer was assigned through another type of struct), and the code after the lock is not dead.

      @param what operation for the warning. *)
  let eval_exp_addr ?(what="unlocking") (a: Queries.ask) exp =
    let ad = a.f (Queries.MayAccess exp) in
    if Queries.AD.may_be_null ad && not (Queries.AD.is_null ad) && get_string "sem.null-pointer.dereference" = "assume_none" then (
      M.warn "%s NULL mutex" what;
      Queries.AD.remove Addr.NullPtr ad
    )
    else
      ad

  let lock man rw may_fail nonzero_return_when_aquired a lv_opt arg =
    let compute_refine_split (e: Addr.t) = match e with
      | Addr a ->
        let arg_e = AddrOf (PreValueDomain.Mval.to_cil a) in
        if not (CilType.Exp.equal arg arg_e) then
          let e' = BinOp (Eq, arg, arg_e, intType) in
          [Events.SplitBranch (e', true)]
        else
          []
      | _ -> []
    in
    match lv_opt with
    | None ->
      Queries.AD.iter (fun e ->
          man.split () (Events.Lock (e, rw) :: compute_refine_split e)
        ) (eval_exp_addr ~what:"locking" a arg);
      if may_fail then
        man.split () [];
      raise Analyses.Deadcode
    | Some lv ->
      let sb = Events.SplitBranch (Lval lv, nonzero_return_when_aquired) in
      Queries.AD.iter (fun e ->
          man.split () (sb :: Events.Lock (e, rw) :: compute_refine_split e);
        ) (eval_exp_addr ~what:"locking" a arg);
      if may_fail then (
        let fail_exp = if nonzero_return_when_aquired then Lval lv else BinOp(Gt, Lval lv, zero, intType) in
        man.split () [Events.SplitBranch (fail_exp, not nonzero_return_when_aquired)]
      );
      raise Analyses.Deadcode



  let return man exp fundec : D.t =
    (* deprecated but still valid SV-COMP convention for atomic block *)
    if get_bool "ana.sv-comp.functions" && String.starts_with fundec.svar.vname ~prefix:"__VERIFIER_atomic_" then
      man.emit (Events.Unlock (LockDomain.Addr.of_var LF.verifier_atomic_var))

  let body man f : D.t =
    (* deprecated but still valid SV-COMP convention for atomic block *)
    if get_bool "ana.sv-comp.functions" && String.starts_with f.svar.vname ~prefix:"__VERIFIER_atomic_" then
      man.emit (Events.Lock (LockDomain.Addr.of_var LF.verifier_atomic_var, true))

  let special (man: (unit, _, _, _) man) lv f arglist : D.t =
    let remove_rw x = x in
    let unlock arg remove_fn =
      Queries.AD.iter (fun e ->
          man.split () [Events.Unlock (remove_fn e)]
        ) (eval_exp_addr (Analyses.ask_of_man man) arg);
      raise Analyses.Deadcode
    in
    let desc = LF.find f in
    match desc.special arglist with
    | Lock { lock = arg; try_ = failing; write = rw; return_on_success = nonzero_return_when_aquired } ->
      lock man rw failing nonzero_return_when_aquired (Analyses.ask_of_man man) lv arg
    | Unlock arg ->
      unlock arg remove_rw
    | Wait { mutex = m_arg; _}
    | TimedWait { mutex = m_arg; _} ->
      (* mutex is unlocked while waiting but relocked when returns *)
      (* emit unlock-lock events for privatization *)
      let ms = eval_exp_addr (Analyses.ask_of_man man) m_arg in
      let held = man.ask MustLockset in
      Queries.AD.iter (fun m ->
          (* Lock the mutex with the offset with which it was held before. *)
          let m = match m with
            | Addr mv when not (LockDomain.MustLockset.is_all held) ->
              LockDomain.MustLockset.fold (fun ml acc ->
                  if LockDomain.MustLock.semantic_equal_mval ml mv = Some true then Addr.Addr (LockDomain.MustLock.to_mval ml) else acc
                ) held m
            | _ -> m
          in
          (* unlock-lock each possible mutex as a split to be dependent *)
          (* otherwise may-point-to {a, b} might unlock a, but relock b *)
          man.split () [Events.Unlock m; Events.Lock (m, true)];
        ) ms;
      raise Deadcode (* splits cover all cases *)
    | _ ->
      ()

end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
