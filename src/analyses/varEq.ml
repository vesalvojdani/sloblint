(** Symbolic expression equalities analysis ([var_eq]). *)

module Addr = ValueDomain.Addr
module Offs = ValueDomain.Offs
module AD = ValueDomain.AD
module Exp = CilType.Exp
module LF = LibraryFunctions
open GoblintCil
open Analyses


module Spec =
struct
  include Analyses.DefaultSpec

  module D =
  struct
    include PartitionDomain.ExpPartitions

    let invariant ~scope ss =
      fold (fun s a ->
          (
            let s' = B.filter (InvariantCil.exp_is_suitable ~scope) s in
            if B.cardinal s' >= 2 then (
              (* instead of returning quadratically many pairwise equalities from a cluster,
                 output linear number of equalities with just one expression *)
              let s'_const, s'_nonconst = B.partition (function Const _ -> true | _ -> false) s' in
              let i =
                match B.choose s'_const with
                | rhs -> (* if the cluster contains a constant, use it as rhs (more intuitive and get deduplicated with IntDomain invariants) *)
                  B.fold (fun lhs a ->
                      let eq = BinOp (Eq, lhs, rhs, intType) in
                      Invariant.(a && of_exp eq)
                    ) s'_nonconst (Invariant.top ()) (* and output an equality with every non-constant lhs (no equalities between two constants) *)
                | exception Not_found -> (* if the cluster contains no constants *)
                  let lhs = B.choose s' in (* choose arbitrary (non-constant) expression for lhs *)
                  let rhss = B.remove lhs s' in (* and exclude it from rhs-s (no point in reflexive equality) *)
                  B.fold (fun rhs a ->
                      let eq = BinOp (Eq, lhs, rhs, intType) in
                      Invariant.(a && of_exp eq)
                    ) rhss (Invariant.top ())
              in
              Invariant.(a && i)
            )
            else (* cannot output any equalities between just 0 or 1 usable expressions *)
              a
          )
        ) ss (Invariant.top ())
  end

  include Analyses.ValueContexts(D)

  let name () = "var_eq"

  let startstate v = D.top ()
  let threadenter man ~multiple lval f args = [D.top ()]
  let threadspawn man ~multiple lval f args fman = man.local
  let exitstate  v = D.top ()

  let typ_equal = CilType.Typ.equal (* TODO: Used to have equality checking, which ignores attributes. Is that needed? *)

  let contains_float_subexp e =
    let visitor = object
      inherit Cil.nopCilVisitor

      method! vexpr e =
        if Cilfacade.isFloatType (Cilfacade.typeOf e) then
          raise Stdlib.Exit;
        DoChildren
    end
    in
    match Cil.visitCilExpr visitor e with
    | _ -> false
    | exception Stdlib.Exit -> true
  let exp_equal e1 e2 =
    CilType.Exp.equal e1 e2 && not (contains_float_subexp e1)

  (* TODO: what does interesting mean? *)
  let rec interesting x =
    match x with
    | AddrOf (Mem (BinOp (IndexPI, a, _i, _)), _os) ->
      interesting a
    | SizeOf _
    | SizeOfE _
    | SizeOfStr _
    | AlignOf _
    | AlignOfE _
    | UnOp  _
    | BinOp _
    | Question _
    | Real _
    | Imag _
    | AddrOfLabel _
    | Const (CStr _ | CWStr _) -> false (* equal strings may have different addresses; MyCFG.unknown_exp is a string, too *)
    | Const _ -> true
    | AddrOf  (Var v2,_)
    | StartOf (Var v2,_)
    | Lval    (Var v2,_) -> true
    | AddrOf  (Mem e,_)
    | StartOf (Mem e,_)
    | Lval    (Mem e,_)
    | CastE (_,_,e)           -> interesting e

  (** Removes textual representation from {!GoblintCil.constant}s.
      This avoids treating the same constant with different textual representation as different. *)
  let remove_textual_representation_visitor = object
    inherit nopCilVisitor
    method! vexpr (e: exp) =
      match e with
      | Const (CInt (z, ik, Some _)) -> ChangeTo (Const (CInt (z, ik, None)))
      | Const (CReal (f, fk, Some _)) -> ChangeTo (Const (CReal (f, fk, None)))
      | _ -> DoChildren
  end

  let normalize_exp e =
    let e = visitCilExpr remove_textual_representation_visitor e in
    constFold true e (* Used to [stripCasts] before [constFold], but that creates mistyped equalities. *)

  (* helper to decide equality *)
  let query_exp_equal ask e1 e2 g s =
    let e1, e2 = Cilfacade.remove_binop_pointer_conversions e1 e2 in
    let e1 = normalize_exp e1 in
    let e2 = normalize_exp e2 in
    if exp_equal e1 e2 then not (Cilfacade.reads_volatile_or_atomic e1) else
      match D.find_class e1 s with
      | Some ss when D.B.mem e2 ss -> true
      | _ -> false

  (** Whether the evaluation of [e] reads a volatile or atomic object, or memory that other threads can access.
      Then the value of [e] may change without a write by the current thread. *)
  let is_shared (ask: Queries.ask) e =
    let is_shared_var v = BaseUtil.is_global ask v || ask.f (IsMultiple v) in
    Cilfacade.exists_read (fun lval ->
        Cilfacade.is_volatile_or_atomic lval ||
        match lval with
        | Var v, _ -> is_shared_var v
        | Mem p, _ ->
          let ad = ask.f (MayPointTo p) in
          AD.is_empty ad || AD.is_top ad || List.exists is_shared_var (AD.to_var_may ad)
      ) e

  (** First bit of the memory that an access of type [t] at offset [o] in an object of type [base] covers, and the bit after its end.
      This is the whole outermost array if an index is not known, or if the rest of the offset does not fit the elements:
      after a cast, the index may count objects of another size.
      @raise SizeOfError
      @raise LenOfArray if nothing is known. *)
  let rec accessed_bits ~base (o: Offs.t) t =
    let shift start (first, stop) = (start + first, start + stop) in
    match unrollType base, o with
    | _, `NoOffset -> (0, bitsSizeOf t)
    | _, `Field (f, o) -> shift (Cilfacade.fieldBitsOffsetOnly f) (accessed_bits ~base:f.ftype o t)
    | base, `Index (i, o') ->
      let elem = match base with
        | TArray (elem, _, _) -> elem
        | _ -> base (* p[0] is *p *)
      in
      let counts_elems = match o', unrollType elem with
        | `NoOffset, _ -> bitsSizeOf t = bitsSizeOf elem
        | `Field (f, _), TComp (c, _) -> CilType.Compinfo.equal f.fcomp c
        | `Index _, TArray _ -> true
        | _, _ -> false
      in
      match ValueDomain.IndexDomain.to_int i, base with
      | Some i, _ when (counts_elems || Z.equal i Z.zero) && Offs.is_definite o' -> shift (Z.to_int i * bitsSizeOf elem) (accessed_bits ~base:elem o' t)
      | _, TArray (_, len, _) when lenOfArray len > 0 -> (0, lenOfArray len * bitsSizeOf elem)
      | _, _ -> raise LenOfArray

  (** Whether the value of an expression may change if the memory at the addresses [written] is written,
      i.e. whether its evaluation reads a byte that is written.
      An object of type [t] is written, or any part of the variables if [t] is not given. *)
  let may_change_by (ask: Queries.ask) ?t written =
    let anywhere = AD.is_top written in
    let written = AD.to_mval written in
    let may_write v =
      anywhere && (v.vglob || v.vaddrof) (* no pointer points to other variables *)
      || List.exists (fun (v', _) -> CilType.Varinfo.equal v v') written
    in
    let may_overlap lval (v, o) (v', o') =
      CilType.Varinfo.equal v v' &&
      match t with
      | None -> true
      | Some t ->
        match accessed_bits ~base:v.vtype o (Cilfacade.typeOfLval lval), accessed_bits ~base:v.vtype o' t with
        | (first, stop), (first', stop') -> first < stop' && first' < stop
        | exception (SizeOfError _ | LenOfArray | Cilfacade.TypeOfError _ | Z.Overflow) -> true
    in
    Cilfacade.exists_read (function
        | (Var v, _) when not (may_write v) -> false
        | _ when anywhere -> true
        | lval ->
          let read = ask.f (MayPointTo (mkAddrOf lval)) in
          AD.is_top read || AD.is_empty read ||
          List.exists (fun r -> List.exists (may_overlap lval r) written) (AD.to_mval read)
      )

  (** Whether the value of an expression may change by an assignment to [lval]. *)
  let may_change ask lval =
    may_change_by ask ~t:(Cilfacade.typeOfLval lval) (ask.f (MayPointTo (mkAddrOf lval)))

  (** Whether the value of an expression may change by a call of the library function [f] with result [lval].
      The function may write any part of the variables that its arguments point to, and all memory if it is unknown. *)
  let may_change_by_call (ask: Queries.ask) lval f args =
    let desc = LF.find f in
    let written ~deep q =
      LibraryDesc.Accesses.find desc.accs ~kind:Write ~deep args
      |> List.fold_left (fun ad e -> AD.join (ask.f (q e)) ad) (AD.empty ())
    in
    let written =
      if List.mem LibraryDesc.InvalidateGlobals desc.attrs then
        AD.top () (* also what globals point to *)
      else
        AD.join (written ~deep:false (fun e -> MayPointTo e)) (written ~deep:true (fun e -> ReachableFrom e))
    in
    let by_args = may_change_by ask written in
    let by_result = Option.map (may_change ask) lval in
    fun e -> by_args e || GobOption.exists (fun changed -> changed e) by_result

  (** Whether [e] contains a formal parameter or a local variable of [f], also if it only takes its address.
      Every activation of [f] has its own. *)
  let has_own_var (f: fundec) e =
    List.exists (fun v -> Basetype.CilExp.occurs v e) (f.sformals @ f.slocals)

  let remove ask lval st =
    let changed = may_change ask lval in
    D.filter (fun e -> not (changed e)) st

  (* Set given lval equal to the result of given expression. On doubt do nothing. *)
  let add_eq ask (lv:lval) (rv:Exp.t) st =
    let rv = normalize_exp rv in
    let lvt = unrollType @@ Cilfacade.typeOfLval lv in
    if interesting rv
    && (isIntegralType lvt || isPointerType lvt)
    && not (is_shared ask (Lval lv))
    && not (is_shared ask rv)
    then D.add_eq (rv,Lval lv) st
    else st

  (* removes all equalities with lval and then tries to make a new one: lval=rval *)
  let assign_eq ask lv rv st =
    let is_bitfield = match snd (removeOffsetLval lv) with
      | Field ({fbitfield = Some _; _}, _) -> true
      | _ -> false
    in
    let st = remove ask lv st in
    let operand = match rv with
      | Lval rlv when typ_equal (Cilfacade.typeOfLval rlv) (Cilfacade.typeOfLval lv) -> mkAddrOf rlv (* rlv may be lv, but does not overlap partially *)
      | _ -> rv
    in
    if is_bitfield (* may not hold the value of rv *)
    || may_change ask lv operand || may_change ask lv (mkAddrOf lv) (* e.g. x = a[x] *)
    then st
    else add_eq ask lv rv st

  (* Probably ok as is. *)
  let body man f = man.local

  (* Assume equalities from expression. *)
  let rec assume ask exp st =
    match exp with
    | BinOp (Eq, e1, e2, t) ->
      begin match Cilfacade.remove_binop_pointer_conversions e1 e2 with
        | Lval lval, exp
        | exp, Lval lval ->
          add_eq ask lval exp st
        | _, _ ->
          st
      end
    | BinOp (LAnd, e1, e2, _) -> (* Handle for unassume. *)
      assume ask e2 (assume ask e1 st)
    | BinOp (LOr, e1, e2, _) -> (* Handle for unassume. *)
      D.join (assume ask e1 st) (assume ask e2 st)
    | _ -> st

  let branch man exp tv =
    if tv then
      assume (Analyses.ask_of_man man) exp man.local
    else
      (* TODO: support != from false branch. *)
      man.local

  (* Just remove things that go out of scope. *)
  let return man exp fundec  =
    D.filter (fun e -> not (has_own_var fundec e)) man.local

  let assign man (lval:lval) (rval:exp) : D.t  =
    assign_eq (Analyses.ask_of_man man) lval rval man.local

  (* First assign arguments to parameters.
     In a recursive call, the variables of f in the arguments and in the state of the caller belong to another activation. *)
  let enter man lval fexp f args =
    let rec fold_left2 f r xs ys =
      match xs, ys with
      | x::xs, y::ys -> fold_left2 f (f r x y) xs ys
      | _ -> r
    in
    let assign_one_param st v exp =
      if has_own_var f exp then st else add_eq (Analyses.ask_of_man man) (Cil.var v) exp st
    in
    let nst =
      try fold_left2 assign_one_param (D.filter (fun e -> not (has_own_var f e)) man.local) f.sformals args
      with SetDomain.Unsupported _ -> (* ignore varargs fr now *) D.top ()
    in
    match D.is_bot man.local with
    | true -> raise Analyses.Deadcode
    | false -> [man.local,nst]

  let combine_env man lval fexp f args fc au (f_ask: Queries.ask) =
    let tainted = f_ask.f Queries.MayBeTainted in
    let d_local =
      (* if we are multithreaded, we run the risk, that some mutex protected variables got unlocked, so in this case caller state goes to top
         TODO: !!Unsound, this analysis does not handle this case -> regtest 63 08!! *)
      if Queries.AD.is_top tainted || ThreadFlag.has_ever_been_multi f_ask then
        D.top ()
      else
        let changed = may_change_by (Analyses.ask_of_man man) tainted in
        D.filter (fun e -> not (changed e)) man.local
    in
    let d = D.meet au d_local in
    match D.is_bot man.local with
    | true -> raise Analyses.Deadcode
    | false -> d

  let combine_assign man lval fexp f args fc st2 (f_ask : Queries.ask) =
    match lval with
    | Some lval -> remove (Analyses.ask_of_man man) lval man.local
    | None -> man.local

  let special man lval f args =
    match (LF.find f).special args, lval with
    | Identity e, Some lval -> assign man lval e
    | _, _ ->
      let changed = may_change_by_call (Analyses.ask_of_man man) lval f args in
      D.filter (fun e -> not (changed e)) man.local

  (* query stuff *)

  let eq_set (e:exp) s =
    match D.find_class e s with
    | None -> Queries.ES.empty ()
    | Some es when D.B.is_bot es -> Queries.ES.bot ()
    | Some es ->
      let et = Cilfacade.typeOf e in
      let add x xs =
        Queries.ES.add (CastE (Internal,et,x)) xs
      in
      D.B.fold add es (Queries.ES.empty ())

  let rec eq_set_clos e s =
    if M.tracing then M.traceli "var_eq" "eq_set_clos %a" d_plainexp e;
    let r = match e with
      | AddrOf (Mem (BinOp (IndexPI, a, i, t)), os) ->
        (* This is not converted to an index in the array, because i may leave it for another row of a matrix. *)
        (* TODO: this applies eq_set_clos under the offset, unlike cases below; should generalize? *)
        Queries.ES.fold (fun e acc -> (* filter_map *)
            match e with
            | StartOf _ as a'
            | CastE (_, _, (StartOf _ as a')) -> (* eq_set adds casts *)
              Queries.ES.add (AddrOf (Mem (BinOp (IndexPI, a', i, t)), os)) acc
            | _ -> acc
          ) (eq_set_clos a s) (Queries.ES.empty ())
      | SizeOf _
      | SizeOfE _
      | SizeOfStr _
      | AlignOf _
      | Const _
      | AlignOfE _
      | UnOp _
      | BinOp _
      | Question _
      | AddrOfLabel _
      | Real _
      | Imag _
      | AddrOf  (Var _,_)
      | StartOf (Var _,_)
      | Lval    (Var _,_) -> eq_set e s
      | AddrOf  (Mem e,ofs) ->
        Queries.ES.map (fun e -> mkAddrOf (mkMem ~addr:e ~off:ofs)) (eq_set_clos e s)
      | StartOf (Mem e,ofs) ->
        Queries.ES.map (fun e -> mkAddrOrStartOf (mkMem ~addr:e ~off:ofs)) (eq_set_clos e s)
      | Lval    (Mem e,ofs) ->
        Queries.ES.map (fun e -> Lval (mkMem ~addr:e ~off:ofs)) (eq_set_clos e s)
      | CastE (k,t,e) ->
        Queries.ES.map (fun e -> CastE (k,t,e)) (eq_set_clos e s)
    in
    if M.tracing then M.traceu "var_eq" "eq_set_clos %a = %a" d_plainexp e Queries.ES.pretty r;
    r


  let query man (type a) (x: a Queries.t): a Queries.result =
    match x with
    | Queries.EvalInt (BinOp (Eq, e1, e2, t)) when query_exp_equal (Analyses.ask_of_man man) e1 e2 man.global man.local ->
      Queries.ID.of_bool (Cilfacade.get_ikind t) true
    | Queries.EqualSet e ->
      let r = eq_set_clos e man.local in
      if M.tracing then M.tracel "var_eq" "equalset %a = %a" d_plainexp e Queries.ES.pretty r;
      r
    | Queries.Invariant context when GobConfig.get_bool "ana.var_eq.invariant.enabled" && GobConfig.get_bool "witness.invariant.exact" -> (* only exact equalities here *)
      let scope = Node.find_fundec man.node in
      D.invariant ~scope man.local
    | _ -> Queries.Result.top x

  let event man e oman =
    match e with
    | Events.Unassume {exp; _} ->
      (* Unassume must forget equalities,
         otherwise var_eq may still have a numeric first iteration equality
         while base has unassumed, causing unnecessary extra evals. *)
      Basetype.CilExp.get_vars exp
      |> List.map Cil.var
      |> List.fold_left (fun st lv ->
          remove (Analyses.ask_of_man man) lv st
        ) man.local
      |> assume (Analyses.ask_of_man man) exp (* Still naive unassume to not lose precision unassuming equalities which we know. *)
      |> D.join man.local
    | Events.Escape vars ->
      if EscapeDomain.EscapedVars.is_top vars then
        D.top ()
      else
        let ask = Analyses.ask_of_man man in
        let remove_var st v =
          remove ask (Cil.var v) st
        in
        List.fold_left remove_var man.local (EscapeDomain.EscapedVars.elements vars)
    | Events.Longjmped {lval} ->
      BatOption.map_default (fun lv ->
          let ask = Analyses.ask_of_man man in
          remove ask lv man.local)
        man.local lval
    | _ ->
      man.local
end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
