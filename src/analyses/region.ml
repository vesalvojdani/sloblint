(** Analysis of disjoint heap regions for dynamically allocated memory ([region]).

    Every value that may hold a pointer has a set of names: owner sub-objects it is connected to, and [•]
    for blocks not yet reachable from any owner. Tracked locals (not global, address never taken) are
    mapped flow-sensitively; every store into memory links the names involved in a flow-insensitive
    partition, stored per owner variable (see {!RegionDomain}). Region answers accesses only for allocated blocks.

    @see <https://doi.org/10.1007/978-3-642-03237-0_13> Seidl, H., Vojdani, V. Region Analysis for Race Detection. *)

open GoblintCil
open Analyses
open RegionDomain

module Spec =
struct
  include Analyses.DefaultSpec

  module D = RegionDomain.D
  module G = RegionDomain.G
  include Analyses.ValueContexts (D)

  (** Global unknowns: [`Left v] the classes with a name of owner [v]; [`Middle ()] the [havoc] flag;
      [`Right f] whether function [f] is started as a thread. *)
  module V =
  struct
    include Printable.Either3Conf (struct include Printable.DefaultConf let expand3 = false end)
        (struct include CilType.Varinfo let name () = "owner" end)
        (Printable.UnitConf (struct let name = "havoc" end))
        (struct include CilType.Varinfo let name () = "thread" end)
    include StdV
    let owner v: t = `Left v
    let havoc: t = `Middle ()
    let thread f: t = `Right f
  end

  module A = RegionDomain.Answer

  let name () = "region"

  type marshal = Dummy.Arg.marshal
  let init marshal = Dummy.Arg.unmarshal marshal
  let finalize () = Dummy.Arg.marshal ()

  (* variables *)

  let tracked (v: varinfo) = not v.vglob && not v.vaddrof

  let is_aggregate t = match unrollType t with TComp _ | TArray _ -> true | _ -> false
  let ptr_or_agg t = match unrollType t with
    | TPtr _ | TComp _ | TArray _ | TBuiltin_va_list _ -> true
    | _ -> false

  let rec passes_union = function
    | NoOffset -> false
    | Field (f, o) -> not f.fcomp.cstruct || passes_union o
    | Index (_, o) -> passes_union o

  let unknown_set () = Names.of_name (Name.of_var (Dummy.unknown ()))
  let with_unknown s = Names.join s (unknown_set ())
  let name_at v o = Names.of_name (Name.of_offset ~tracked v o)

  (* Does [e] read anything but tracked variables (after constant folding)? *)
  let reads_memory e =
    let rec exp = function
      | Lval lv -> lval lv
      | AddrOf lv | StartOf lv -> addr lv
      | UnOp (_, e, _) | CastE (_, _, e) | Real e | Imag e | SizeOfE e | AlignOfE e -> exp e
      | BinOp (_, a, b, _) -> exp a || exp b
      | Question (c, a, b, _) -> exp c || exp a || exp b
      | _ -> false
    and lval = function
      | Var v, o -> not (tracked v) || offs o
      | Mem _, _ -> true
    and addr = function
      | Var _, o -> offs o
      | Mem e, o -> exp e || offs o
    and offs = function
      | NoOffset -> false
      | Field (_, o) -> offs o
      | Index (i, o) -> exp i || offs o
    in
    exp (Cil.constFold true e)

  let pointee t = match unrollType t with TPtr (t, _) -> t | _ -> voidType
  let is_byte_type t = isVoidType t || Cilfacade.isCharType t

  (* Pointer arithmetic [p ± i] on a character or void pointer with an offset that is constant after folding. *)
  let rec const_byte_arith = function
    | CastE (_, t, e) when isPointerType t && is_byte_type (pointee t) -> const_byte_arith e
    | BinOp ((PlusPI | IndexPI | MinusPI), p, i, _) when is_byte_type (pointee (Cilfacade.typeOf p)) && isConstant (Cil.constFold true i) -> Some p
    | _ -> None

  (* Casts between pointer types removed. *)
  let rec strip_ptr_casts = function
    | CastE (_, t, e) when isPointerType t && isPointerType (Cilfacade.typeOf e) -> strip_ptr_casts e
    | e -> e

  (* names of a value: the table "Names of a value" *)

  let rec names l d (e: exp): Names.t =
    match e with
    | _ when CilType.Exp.equal e MyCFG.unknown_exp -> unknown_set ()
    | Lval lv -> lval_names l d lv
    | AddrOf lv | StartOf lv -> addr_names l d lv
    | CastE (_, t, e') when isPointerType t && Cilfacade.isStructOrUnionType (pointee t) && Option.is_some (const_byte_arith e') ->
      (* container_of: an owner name with a path is cut to its variable if the variable has a sub-object
         of the target type anywhere, and kept otherwise (a pointer to a struct type points into a variable
         only at a sub-object of that type); byte arithmetic cast to any other pointer type is cut to the
         variable below *)
      let typ = pointee t in
      let cut ((_, p) as n) = match p with `NoOffset -> n | _ when Name.var_contains_type ~typ n -> Name.to_var n | _ -> n in
      cut_closed l cut (names l d (Option.get (const_byte_arith e')))
    | CastE (_, t, e') ->
      let from_int = not (ptr_or_agg (Cilfacade.typeOf e')) in
      if isPointerType t && from_int then
        if isZero (Cil.constFold true e') then Names.empty ()
        else
          let n = names l d e' in
          if Names.is_empty n || reads_memory e' then with_unknown n else n
      else names l d e'
    | UnOp (LNot, _, _) -> Names.empty ()
    | UnOp ((Neg | BNot), e', _) -> cut_closed l Name.to_var (names l d e')
    | Real e' | Imag e' -> names l d e'
    | BinOp ((Lt | Gt | Le | Ge | Eq | Ne | LAnd | LOr | MinusPP), _, _, _) -> Names.empty ()
    | BinOp ((PlusPI | IndexPI | MinusPI), p, i, _) ->
      let n = names l d p in
      if is_byte_type (pointee (Cilfacade.typeOf p)) then cut_closed l Name.to_var n
      else cut_closed l (fun n -> if Name.is_symbolic n then Name.cut_last_index n else Name.to_var n) n
    | BinOp (_, a, b, _) ->
      (* integer arithmetic and bit operations: an address moved as an integer may land anywhere in its variable *)
      cut_closed l Name.to_var (Names.join (names l d a) (names l d b))
    | Question (_, a, b, _) -> Names.join (names l d a) (names l d b)
    | Const _ | SizeOf _ | SizeOfE _ | SizeOfStr _ | AlignOf _ | AlignOfE _ | AddrOfLabel _ -> Names.empty ()

  (* The value read from lvalue [lv]. *)
  and lval_names l d ((host, o) as lv) =
    let t = Cilfacade.typeOfLval lv in
    match host with
    | Var x when tracked x ->
      if ptr_or_agg t || (o = NoOffset && not (is_aggregate x.vtype)) || passes_union o then D.find x d
      else Names.empty ()
    | _ ->
      let cell = addr_names l d lv in
      if ptr_or_agg t || passes_union o || is_private l cell then cell else Names.empty ()

  (* The names of the memory denoted by [lv] (its address). *)
  and addr_names l d (host, o) =
    match host with
    | Var v when isFunctionType v.vtype -> Names.empty ()
    | Var v -> name_at v o
    | Mem p -> deref l d p

  (* Names of the memory reached through pointer [p]: the closure of its names, cut to its pointee type. *)
  and deref l d p = RegionDomain.deref l ~typ:(pointee (Cilfacade.typeOf p)) (names l d p)

  (* The names of the memory an access through address expression [e] touches. *)
  let access_names l d e = match e with
    | AddrOf lv | StartOf lv -> addr_names l d lv
    | _ when isPointerType (Cilfacade.typeOf e) -> deref l d e
    | _ -> Names.empty ()

  (* transfer *)

  (* What the analysis reads from the global unknowns of [man]. *)
  let lookup man = {
    find = (fun v -> G.part (man.global (V.owner v)));
    havoc = (fun () -> G.flag (man.global V.havoc));
  }

  let set_havoc man = man.sideg V.havoc (G.of_flag true)

  let link man d s =
    let (c, d) = RegionDomain.link d s in
    Option.iter (fun c -> let p = G.of_part (Part.add c (Part.empty ())) in List.iter (fun v -> man.sideg (V.owner v) p) (owners c)) c;
    d

  (** Store a value with names [n] into [lv]; [index] maintains the symbolic indices when [lv] is a tracked
      scalar: [`Assign rval] for an assignment, [`Kill] for a call or library result. *)
  let store man d (lv: lval) (n: Names.t) ~index =
    match lv with
    | Var x, o when tracked x ->
      if o = NoOffset && not (is_aggregate x.vtype) then
        let d = D.set x n d in
        match index with `Assign e -> D.index_assigned x e d | `Kill -> D.kill x d
      else if ptr_or_agg (Cilfacade.typeOfLval lv) then D.set x (Names.join (D.find x d) n) d
      else if Names.is_empty n then d
      else link man d (with_unknown n) (* a named integer in a field or element: not remembered there *)
    | _ when Names.is_empty n -> d
    | _ when ptr_or_agg (Cilfacade.typeOfLval lv) ->
      let l = lookup man in
      let cell = addr_names l d lv in
      if is_top l cell then set_havoc man;
      link man d (Names.join cell n)
    | _ -> link man d (with_unknown n)

  let assign man (lv: lval) (rval: exp): D.t =
    let d = man.local in
    store man d lv (names (lookup man) d rval) ~index:(`Assign rval)

  let branch man (exp: exp) (tv: bool): D.t = man.local
  let body man (f: fundec): D.t = man.local

  (* Callee state [d] with [formals] bound to [actuals]: tracked formals directly, address-taken formals
     through a store; a formal without actual gets [#unknown]; a surplus actual is linked with [#unknown]. *)
  let rec bind_formals man d formals actuals = match formals, actuals with
    | x :: fs, n :: ns -> bind_formals man (store man d (Var x, NoOffset) n ~index:`Kill) fs ns
    | x :: fs, [] -> bind_formals man (store man d (Var x, NoOffset) (unknown_set ()) ~index:`Kill) fs []
    | [], n :: ns -> bind_formals man (if Names.is_empty n then d else link man d (with_unknown n)) [] ns
    | [], [] -> d

  let enter man (lval: lval option) (f: fundec) (args: exp list): (D.t * D.t) list =
    let l = lookup man in
    let locals = f.sformals @ f.slocals in
    let actuals = List.map (fun e -> Names.cut_vars locals (names l man.local e)) args in
    [man.local, bind_formals man (D.entry ()) f.sformals actuals]

  let return man (exp: exp option) (f: fundec): D.t =
    let r = match exp with Some e -> names (lookup man) man.local e | None -> Names.empty () in
    let d = D.set_ret r man.local in
    let d =
      if G.flag (man.global (V.thread f.svar)) then link man d (Names.join r (Names.of_name (Name.of_var (Dummy.threadret ()))))
      else d
    in
    let locals = f.sformals @ f.slocals in
    (D.M.empty (), Names.cut_vars locals (D.ret d), Names.cut_vars locals (D.fresh_in d))

  let combine_env man lval fexp f args fc (au: D.t) f_ask =
    promote_from_callee ~callee_fresh_in:(D.fresh_in au) man.local

  let combine_assign man (lval: lval option) fexp (f: fundec) args fc (au: D.t) (f_ask: Queries.ask): D.t =
    match lval with
    | Some lv -> store man man.local lv (D.ret au) ~index:`Kill
    | None -> man.local

  (* Library tables (section "Transfer", library calls), completed from one pass over all specified library
     functions. Arguments are counted from 0. *)

  (* A table from function names to entries, built once; the first entry of a name counts. *)
  let table (l: (string * 'a) list): string -> 'a option =
    let h = Hashtbl.create (List.length l) in
    List.iter (fun (k, v) -> Hashtbl.replace h k v) (List.rev l);
    Hashtbl.find_opt h
  let set (l: string list): string -> bool =
    let h = Hashtbl.create (List.length l) in
    List.iter (fun k -> Hashtbl.replace h k ()) l;
    Hashtbl.mem h

  (** Functions returning a pointer into one of their arguments: [`Arg i] the pointer argument [i];
      [`Past i] a pointer further into argument [i], cut to its variable as for byte arithmetic;
      [`Or_new i] the same as [`Arg i], or [{#unknown}] when that argument is a null constant (the
      library allocates); [`Deref i] the pointer stored where argument [i] points. Specials with a
      destination are handled in [returned]. *)
  let returns_arg = table [
    "strchr", [`Arg 0]; "__builtin_strchr", [`Arg 0]; "strrchr", [`Arg 0]; "strchrnul", [`Arg 0];
    "strpbrk", [`Arg 0]; "strcasestr", [`Arg 0]; "memchr", [`Arg 0]; "memrchr", [`Arg 0];
    "rawmemchr", [`Arg 0]; "stpcpy", [`Past 0]; "basename", [`Arg 0]; "dirname", [`Arg 0];
    "fgets", [`Arg 0]; "__fgets_alias", [`Arg 0]; "__fgets_chk", [`Arg 0];
    "strtok_r", [`Arg 0; `Deref 2]; "strsep", [`Deref 0];
    "getcwd", [`Or_new 0]; "realpath", [`Or_new 1];
    "memmem", [`Arg 0]; "__xpg_basename", [`Arg 0]; "mkdtemp", [`Arg 0]; "wcscat", [`Arg 0]; "gcvt", [`Arg 2];
    "inet_ntop", [`Arg 2]; "__inet_ntop_alias", [`Arg 2]; "__inet_ntop_chk", [`Arg 2]; "__inet_ntop_chk_warn", [`Arg 2];
    "localtime_r", [`Arg 1]; "gmtime_r", [`Arg 1];
    "__atomic_load_n", [`Deref 0]; "atomic_load", [`Deref 0]; "atomic_load_explicit", [`Deref 0];
  ]

  (** Functions whose pointer result points to memory of the library that holds no bytes of an argument. *)
  let returns_library = set [
    "fopen"; "fdopen"; "freopen"; "popen"; "fopencookie"; "opendir"; "fdopendir"; "readdir"; "gzopen"; "gzdopen";
    "dlopen"; "dlsym"; "dlerror"; "iconv_open"; "getenv"; "strerror"; "strsignal"; "hstrerror"; "gai_strerror";
    "clnt_sperrno"; "zError"; "zlibVersion"; "lzma_version_string"; "pcre_version"; "inet_ntoa"; "l64a"; "crypt";
    "ecvt"; "fcvt"; "localtime"; "gmtime"; "asctime"; "ctime"; "getdate"; "localeconv"; "nl_langinfo"; "nl_langinfo_l";
    "gethostbyname"; "gethostbyaddr"; "gethostent"; "getpwnam"; "getpwuid"; "getpwent"; "getgrnam"; "getgrgid"; "getgrent";
    "getservbyname"; "getservbyport"; "getservent"; "getprotobyname"; "getprotobynumber"; "getprotoent";
    "getnetbyname"; "getnetbyaddr"; "getnetent"; "getutxent"; "getutxid"; "getutxline"; "pututxline"; "getlogin";
    "getpass"; "ttyname"; "ptsname"; "hsearch"; "pthread_getspecific"; "dbm_open"; "dbm_fetch"; "dbm_firstkey";
    "dbm_nextkey"; "fts_open"; "fts_read"; "__errno_location"; "__errno"; "__error"; "__h_errno_location";
    "__ctype_b_loc"; "__ctype_tolower_loc"; "__ctype_toupper_loc"; "__builtin_return_address"; "pcre_compile";
    "pcre_compile2"; "pcre_study"; "kmem_cache_create"; "clntudp_create"; "clntudp_bufcreate"; "svctcp_create";
    "svcudp_create"; "authunix_create_default"; "PL_NewHashTable"; "initscr"; "newterm"; "keyname";
  ]

  (** Functions that keep a pointer argument beyond the call (in library state or for another thread). *)
  let keeps_arg = table [
    "pthread_setspecific", 1; "putenv", 0; "setvbuf", 1; "setbuf", 1; "strtok", 0; "hsearch", 0;
    "epoll_ctl", 3; "timer_create", 1; "fopencookie", 0; "usb_submit_urb", 0; "openlog", 0; "getopt", 1;
    "getopt_long", 1;
  ]

  (** Functions that write through a [T **] argument a pointer into another argument, with the positions
      of those [T **] arguments: the end of the parsed string ([strtol] family), the result argument of
      the [_r] lookups, the advanced buffers of [iconv], the rest of the string ([strtok_r]). *)
  let writes_arg_through = table [
    "strtok_r", [2]; "strtol", [1]; "strtoll", [1]; "strtoul", [1]; "strtoull", [1]; "strtod", [1]; "__strtol_internal", [1];
    "strtoul__extinline", [1]; "gethostbyname_r", [4]; "gethostbyaddr_r", [6]; "getservbyname_r", [5];
    "readdir_r", [2]; "iconv", [1; 3];
  ]

  (** Functions whose result is new memory holding a copy of an argument. *)
  let returns_copy = set ["strdup"; "__strdup"; "strndup"; "__strndup"]

  (** Functions with a [Memcpy] special whose result points past the start of the destination (after the
      copied bytes): cut to the destination's variable. The others return the destination itself. *)
  let advances_dest = set ["mempcpy"; "__builtin___mempcpy_chk"; "memccpy"]

  (** Functions that store a value through a pointer argument: the target argument; the stored value,
      [`Val i] argument [i] or [`Ptr i] what argument [i] points to; whether the old value of the target
      is returned; and an argument through which the old value is written back (compare-exchange
      writes it to [*expected]; [__atomic_exchange] to [*ret]). Arguments are counted from 0. *)
  let stores_through =
    table @@
    let c11 name v ret back = [name, (0, v, ret, back); name ^ "_explicit", (0, v, ret, back)] in
    [
      "__atomic_store_n", (0, `Val 1, false, None);
      "__atomic_store", (0, `Ptr 1, false, None);
      "__atomic_exchange_n", (0, `Val 1, true, None);
      "__atomic_exchange", (0, `Ptr 1, false, Some 2);
      "__atomic_compare_exchange_n", (0, `Val 2, false, Some 1);
      "__atomic_compare_exchange", (0, `Ptr 2, false, Some 1);
      "__sync_lock_test_and_set", (0, `Val 1, true, None);
      "__sync_val_compare_and_swap", (0, `Val 2, true, None);
      "__sync_bool_compare_and_swap", (0, `Val 2, false, None);
      "atomic_init", (0, `Val 1, false, None);
    ]
    @ c11 "atomic_store" (`Val 1) false None
    @ c11 "atomic_exchange" (`Val 1) true None
    @ c11 "atomic_compare_exchange_strong" (`Val 2) false (Some 1)
    @ c11 "atomic_compare_exchange_weak" (`Val 2) false (Some 1)

  (* Can an object of type [t] hold a pointer to data? Pointers to functions do not count. *)
  let rec holds_pointer t = match unrollType t with
    | TPtr (t, _) -> not (isFunctionType t)
    | TBuiltin_va_list _ -> true
    | TArray (t, _, _) -> holds_pointer t
    | TComp (ci, _) -> List.exists (fun f -> holds_pointer f.ftype) ci.cfields
    | _ -> false

  (* The pointer type through which [f] writes argument [e]: the declared parameter type, else the
     argument's own type before conversion. [e] is one of [args] itself, as [LibraryDesc.Accesses.find]
     returns them, so physical equality finds its position even if another argument is equal to it. *)
  let written_type (f: varinfo) args e =
    let rec pos i = function [] -> None | a :: r -> if a == e then Some i else pos (i + 1) r in
    match unrollType f.vtype, pos 0 args with
    | TFun (_, Some formals, _, _), Some i when i < List.length formals ->
      let (_, t, _) = List.nth formals i in t
    | _ -> Cilfacade.typeOf (stripCasts e)

  (* Arguments whose targets may receive pointers the analysis does not see: written ones whose target
     type can hold a pointer, by the declared parameter type or by the argument's own type with casts
     stripped; a deeply written argument also when its own target type is [void]. *)
  let written_with_pointers (f: varinfo) (desc: LibraryDesc.t) args =
    let own e = pointee (Cilfacade.typeOf (stripCasts e)) in
    let typed e = holds_pointer (pointee (written_type f args e)) || holds_pointer (own e) in
    let deep = List.filter (fun e -> typed e || isVoidType (own e)) (LibraryDesc.Accesses.find desc.accs ~kind:Write ~deep:true args) in
    let shallow = List.filter typed (LibraryDesc.Accesses.find desc.accs ~kind:Write ~deep:false args) in
    deep @ shallow

  (* Arguments the function only reads whose static target type, casts stripped, can hold a pointer
     ([write(fd, &p, sizeof p)]): the bytes of a pointer leave the analysed code. *)
  let read_with_pointers (desc: LibraryDesc.t) args =
    let written = LibraryDesc.Accesses.find desc.accs ~kind:Write args in
    List.filter (fun e ->
        not (List.exists (CilType.Exp.equal e) written) && holds_pointer (pointee (Cilfacade.typeOf (stripCasts e)))
      ) (LibraryDesc.Accesses.find desc.accs ~kind:Read args)

  (** Library calls other than allocation, by the function's specification. *)
  let library_call man d (lval: lval option) (f: varinfo) (desc: LibraryDesc.t) (args: exp list): D.t =
    let l = lookup man in
    let specified = LibraryFunctions.is_specified f in
    let special = desc.special args in
    (* Base (special_unknown_invalidate in base.ml) invalidates all globals exactly for functions with
       the InvalidateGlobals attribute, which unknown functions get from sem.unknown_function.invalidate.globals. *)
    if List.mem LibraryDesc.InvalidateGlobals desc.attrs then set_havoc man;
    let arg i = List.nth_opt args i in
    let names_of = function Some e -> names l d e | None -> Names.empty () in
    let union = List.fold_left (fun acc e -> Names.join acc (names l d e)) (Names.empty ()) in
    let pointer_args = List.filter (fun e -> isPointerType (Cilfacade.typeOf e)) args in
    (* what escapes to code that is not analysed *)
    let escaping =
      if not specified then union args
      else
        let kept = match special, keeps_arg f.vname with
          | Globalize e, _ -> names l d e
          | _, Some i -> names_of (arg i)
          | _, None -> Names.empty ()
        in
        (* the memory a buffer argument reaches; an aggregate passed by value: the pointers it holds *)
        let buffer e = if isPointerType (Cilfacade.typeOf e) then access_names l d e else names l d e in
        let buffers l = List.fold_left (fun acc e -> Names.join acc (buffer e)) (Names.empty ()) l in
        let accessed = match special with
          | Unknown when Option.is_some (stores_through f.vname) -> buffers (written_with_pointers f desc args)
          | Unknown ->
            (* the [T **] arguments of [writes_arg_through] are handled below, without [#unknown] *)
            let through = List.filter_map arg (Option.value ~default:[] (writes_arg_through f.vname)) in
            let mine e = not (List.memq e through) in
            buffers (List.filter mine (written_with_pointers f desc args @ read_with_pointers desc args))
          | _ -> Names.empty ()
        in
        Names.join kept accessed
    in
    let d = if Names.is_empty escaping then d else link man d (with_unknown escaping) in
    (* a pointer into another argument written through a [T **] argument *)
    let d = match writes_arg_through f.vname, special with
      | Some is, Unknown when specified ->
        let through = List.filter_map arg is in
        let target = List.fold_left (fun acc e -> Names.join acc (access_names l d e)) (Names.empty ()) through in
        if Names.is_empty target then d
        else link man d (Names.join target (union (List.filter (fun e -> not (List.memq e through)) pointer_args)))
      | _ -> d
    in
    (* a store through a pointer argument: [old = *target; *target = value; *back = old] *)
    let (d, old) = match stores_through f.vname, special with
      | Some (t, v, returns_old, back), Unknown when specified ->
        (match arg t with
         | Some target ->
           let target = (Mem (strip_ptr_casts target), NoOffset) in
           let through e = lval_names l d (Mem (strip_ptr_casts e), NoOffset) in
           let value = match v with `Val i -> names_of (arg i) | `Ptr i -> Option.fold ~none:(Names.empty ()) ~some:through (arg i) in
           let old = lval_names l d target in
           let d = store man d target value ~index:`Kill in
           let d = match Option.bind back arg with Some e -> store man d (Mem (strip_ptr_casts e), NoOffset) old ~index:`Kill | None -> d in
           (d, if returns_old then Some old else None)
         | None -> (d, None))
      | _ -> (d, None)
    in
    let threadret = Names.of_name (Name.of_var (Dummy.threadret ())) in
    let d = match special with
      | Memcpy { dest; src; _ } ->
        link man d (cut_closed l Name.to_var (Names.join (names l d dest) (names l d src)))
      | ThreadJoin { ret_var; _ } when not (isZero (Cil.constFold true ret_var)) ->
        link man d (Names.join (deref l d ret_var) threadret)
      | ThreadExit { ret_val } -> link man d (Names.join (names l d ret_val) threadret)
      | _ -> d
    in
    match lval with
    | None -> d
    | Some lv when specified && returns_copy f.vname ->
      (* new memory: [•] in a tracked variable; any other cell needs nothing, as for allocation *)
      (match lv with
       | Var x, _ when tracked x -> store man d lv (Names.fresh ()) ~index:`Kill
       | _ -> d)
    | Some lv ->
      let source = function
        | `Arg i -> names_of (arg i)
        | `Past i -> cut_closed l Name.to_var (names_of (arg i))
        | `Deref i -> (match arg i with Some e -> lval_names l d (Mem e, NoOffset) | None -> Names.empty ())
        | `Or_new i -> (match arg i with Some e when not (isZero (Cil.constFold true e)) -> names l d e | _ -> unknown_set ())
      in
      let returned = match special with
        | Memcpy { dest; _ } when advances_dest f.vname -> Some (cut_closed l Name.to_var (names l d dest))
        | Memcpy { dest; _ } | Memset { dest; _ } | Strcpy { dest; _ } | Strcat { dest; _ } -> Some (names l d dest)
        | Strstr { haystack; _ } -> Some (names l d haystack)
        | Identity e -> Some (names l d e)
        | _ when Option.is_some old -> old
        | _ when specified ->
          Option.map (List.fold_left (fun acc s -> Names.join acc (source s)) (Names.empty ())) (returns_arg f.vname)
        | _ -> None
      in
      let n = match returned with
        | Some n -> n
        | None when not specified -> unknown_set ()
        | None when not (ptr_or_agg (Cilfacade.typeOfLval lv)) -> Names.empty ()
        | None when returns_library f.vname -> unknown_set ()
        | None -> with_unknown (union pointer_args) (* it may point into any pointer argument *)
      in
      store man d lv n ~index:`Kill

  let special man (lval: lval option) (f: varinfo) (args: exp list): D.t =
    (* an address held in an integer, passed to any library function, leaves the analysed code *)
    let scalars = List.fold_left (fun acc e ->
        if ptr_or_agg (Cilfacade.typeOf e) then acc else Names.join acc (names (lookup man) man.local e)
      ) (Names.empty ()) args
    in
    let d = if Names.is_empty scalars then man.local else link man man.local (with_unknown scalars) in
    let desc = LibraryFunctions.find f in
    match desc.special args, lval with
    | (Malloc _ | Calloc _ | Alloca _), Some ((Var x, _) as lv) when tracked x -> store man d lv (Names.fresh ()) ~index:`Kill
    | (Malloc _ | Calloc _ | Alloca _), _ -> d
    | Realloc { ptr; _ }, Some lv ->
      let n = names (lookup man) d ptr in
      let n = match lv with Var x, _ when tracked x -> Names.join n (Names.fresh ()) | _ -> n in
      store man d lv n ~index:`Kill
    | Realloc _, None -> d
    | _ -> library_call man d lval f desc args

  (* Inline assembly: inputs with names are linked with [#unknown], outputs are assigned [{#unknown}]. *)
  let asm man =
    match man.edge with
    | MyCFG.ASM (_, outs, ins) ->
      let n = List.fold_left (fun acc (_, _, e) -> Names.join acc (names (lookup man) man.local e)) (Names.empty ()) ins in
      let d = if Names.is_empty n then man.local else link man man.local (with_unknown n) in
      List.fold_left (fun d (_, _, lv) -> store man d lv (unknown_set ()) ~index:`Kill) d outs
    | _ -> man.local

  (* threads *)

  let startstate v = D.entry ()
  let exitstate v = D.entry ()

  let threadenter man ~multiple lval (f: varinfo) args =
    match Cilfacade.find_varinfo_fundec f with
    | fd ->
      let actuals = if fd.sformals = [] then [] else [Names.of_name (Name.of_var (Dummy.arg f))] in
      [bind_formals man (D.entry ()) fd.sformals actuals]
    | exception Not_found -> [D.entry ()]

  let threadspawn man ~multiple lval (f: varinfo) args fman =
    man.sideg (V.thread f) (G.of_flag true);
    let l = lookup man in
    let a = List.fold_left (fun acc e -> Names.join acc (names l man.local e)) (Names.empty ()) args in
    match Cilfacade.find_varinfo_fundec f with
    | _ -> link man man.local (Names.join a (Names.of_name (Name.of_var (Dummy.arg f))))
    | exception Not_found ->
      (* a thread running code that is not analysed: as a call without definition (Base.threadenter
         invalidates through special_unknown_invalidate) *)
      if List.mem LibraryDesc.InvalidateGlobals (LibraryFunctions.find ~nowarn:true f).attrs then set_havoc man;
      link man man.local (with_unknown a)

  (* answers *)

  let query man (type a) (q: a Queries.t): a Queries.result =
    match q with
    | Queries.Regions e ->
      let l = lookup man in
      List.fold_left (fun ls n -> Queries.LS.add n ls) (Queries.LS.empty ()) (regions l (access_names l man.local e))
    | _ -> Queries.Result.top q

  let access man (a: Queries.access): A.t =
    match a with
    | Memory { exp; var_opt = Some v; _ } when man.ask (Queries.IsAllocVar v) ->
      let l = lookup man in
      classify l (access_names l man.local exp)
    | _ -> A.NoOpinion
end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
