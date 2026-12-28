(** Analysis of disjoint heap regions for dynamically allocated memory ([region]).

    Every value that may hold a pointer has a set of names: owner sub-objects it is connected to, and [•]
    for blocks not yet reachable from any owner. Tracked locals (not global, address never taken) are
    mapped flow-sensitively; every store into memory links the names involved in a flow-insensitive
    partition, stored per owner variable (see {!RegionDomain}). Region answers accesses only for allocated blocks.

    @see <https://doi.org/10.1007/978-3-642-03237-0_13> Seidl, H., Vojdani, V. Region Analysis for Race Detection. *)

open GoblintCil
open Analyses
open RegionDomain

(** Library tables of the region analysis, by function name. Arguments are counted from 0. *)
module Library =
struct
  (** A table from function names to entries. *)
  type 'a table = {
    entries: (string * 'a) list; (** the entries, in the order given *)
    find: string -> 'a option;
  }

  (** The table of [entries]; [Invalid_argument] if a name occurs twice. *)
  let table (entries: (string * 'a) list): 'a table =
    let h = Hashtbl.create (List.length entries) in
    List.iter (fun (k, v) ->
        if Hashtbl.mem h k then invalid_arg ("Region.Library.table: duplicate entry " ^ k);
        Hashtbl.add h k v
      ) entries;
    { entries; find = Hashtbl.find_opt h }

  let set (l: string list): unit table = table (List.map (fun k -> (k, ())) l)
  let mem (t: unit table) k = Option.is_some (t.find k)

  (** Where a pointer result comes from. *)
  type source =
    | Arg of int (** the pointer argument *)
    | Past of int (** a pointer further into the argument, cut to its variable as for byte arithmetic *)
    | Or_new of int (** as [Arg], or [{#unknown}] when the argument is a null constant (the library allocates) *)
    | Deref of int (** the pointer stored where the argument points *)

  (** Functions returning a pointer into one of their arguments. Specials with a destination are
      handled by [Spec.returned_names]. *)
  let returns_arg = table [
    "strchr", [Arg 0]; "__builtin_strchr", [Arg 0]; "strrchr", [Arg 0]; "strchrnul", [Arg 0];
    "strpbrk", [Arg 0]; "strcasestr", [Arg 0]; "memchr", [Arg 0]; "memrchr", [Arg 0];
    "rawmemchr", [Arg 0]; "stpcpy", [Past 0]; "basename", [Arg 0]; "dirname", [Arg 0];
    "fgets", [Arg 0]; "__fgets_alias", [Arg 0]; "__fgets_chk", [Arg 0];
    "strtok_r", [Arg 0; Deref 2]; "strsep", [Deref 0];
    "getcwd", [Or_new 0]; "realpath", [Or_new 1];
    "memmem", [Arg 0]; "__xpg_basename", [Arg 0]; "mkdtemp", [Arg 0]; "wcscat", [Arg 0]; "gcvt", [Arg 2];
    "inet_ntop", [Arg 2]; "__inet_ntop_alias", [Arg 2]; "__inet_ntop_chk", [Arg 2]; "__inet_ntop_chk_warn", [Arg 2];
    "localtime_r", [Arg 1]; "gmtime_r", [Arg 1];
    "__atomic_load_n", [Deref 0]; "atomic_load", [Deref 0]; "atomic_load_explicit", [Deref 0];
  ]

  let source_position = function Arg i | Past i | Or_new i | Deref i -> i

  (** Functions whose pointer result points to memory of the library that holds no bytes of an argument. *)
  let returns_library = set [
    "fopen"; "fdopen"; "freopen"; "popen"; "fopencookie"; "opendir"; "fdopendir"; "readdir"; "gzopen"; "gzdopen";
    "dlopen"; "dlsym"; "dlerror"; "iconv_open"; "getenv"; "strerror"; "strsignal"; "hstrerror"; "gai_strerror";
    "clnt_sperrno"; "zError"; "zlibVersion"; "lzma_version_string"; "pcre_version"; "inet_ntoa"; "l64a"; "crypt";
    "ecvt"; "fcvt"; "localtime"; "gmtime"; "asctime"; "ctime"; "getdate"; "localeconv"; "nl_langinfo"; "nl_langinfo_l";
    "gethostbyname"; "gethostbyaddr"; "gethostent"; "getpwnam"; "getpwuid"; "getpwent"; "getgrnam"; "getgrgid"; "getgrent";
    "getservbyname"; "getservbyport"; "getservent"; "getprotobyname"; "getprotobynumber"; "getprotoent";
    "getnetbyname"; "getnetbyaddr"; "getnetent"; "getutxent"; "getutxid"; "getutxline"; "getlogin";
    "getpass"; "ttyname"; "ptsname"; "hsearch"; "pthread_getspecific"; "dbm_open"; "dbm_fetch"; "dbm_firstkey";
    "dbm_nextkey"; "fts_open"; "fts_read"; "__errno_location"; "__errno"; "__error"; "__h_errno_location";
    "__ctype_b_loc"; "__ctype_tolower_loc"; "__ctype_toupper_loc"; "__builtin_return_address"; "pcre_compile";
    "pcre_compile2"; "pcre_study"; "kmem_cache_create"; "clntudp_create"; "clntudp_bufcreate"; "svctcp_create";
    "svcudp_create"; "authunix_create_default"; "PL_NewHashTable"; "initscr"; "newterm"; "keyname";
  ]

  (** Functions that keep a pointer argument beyond the call (in library state or for another thread),
      with its position. *)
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

  (** The value a function of [stores_through] stores. *)
  type stored =
    | Val of int (** the argument *)
    | Ptr of int (** what the argument points to *)

  (** A store through argument 0: [old = *arg0; *arg0 = value; *back = old]. *)
  type store = {
    value: stored;
    returns_old: bool; (** the result is [old] *)
    back: int option; (** the argument through which [old] is written back: [*expected] of a
                          compare-exchange, [*ret] of [__atomic_exchange] *)
  }

  (** Functions that store a value through argument 0. *)
  let stores_through =
    let s value returns_old back = { value; returns_old; back } in
    let c11 name st = [name, st; name ^ "_explicit", st] in
    table @@ [
      "__atomic_store_n", s (Val 1) false None;
      "__atomic_store", s (Ptr 1) false None;
      "__atomic_exchange_n", s (Val 1) true None;
      "__atomic_exchange", s (Ptr 1) false (Some 2);
      "__atomic_compare_exchange_n", s (Val 2) false (Some 1);
      "__atomic_compare_exchange", s (Ptr 2) false (Some 1);
      "__sync_lock_test_and_set", s (Val 1) true None;
      "__sync_val_compare_and_swap", s (Val 2) true None;
      "__sync_bool_compare_and_swap", s (Val 2) false None;
      "atomic_init", s (Val 1) false None;
    ]
    @ c11 "atomic_store" (s (Val 1) false None)
    @ c11 "atomic_exchange" (s (Val 1) true None)
    @ c11 "atomic_compare_exchange_strong" (s (Val 2) false (Some 1))
    @ c11 "atomic_compare_exchange_weak" (s (Val 2) false (Some 1))
end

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

  (* variables *)

  (* Does constraint [c] of an inline assembly operand allow memory? Then the assembly may get the address of
     the operand and keep it, also when the operand is only written. *)
  let allows_memory c = String.exists (fun l -> String.contains "moVgX<>" l) c

  (** The variables that are memory operands of inline assembly, by [vid]. CIL sets [vaddrof] only for [&x] and
      for arrays used as expressions. *)
  let asm_memory_operands: (int, unit) Hashtbl.t ResettableLazy.t = ResettableLazy.from_fun (fun () ->
      let h = Hashtbl.create 113 in
      let operand constr = function
        | (Var v, _) when allows_memory constr -> Hashtbl.replace h v.vid ()
        | _ -> ()
      in
      let visitor = object
        inherit nopCilVisitor
        method! vexpr _ = SkipChildren
        method! vstmt s =
          (match s.skind with
           | Asm { outputs; inputs; _ } ->
             List.iter (fun (_, constr, lv) -> operand constr lv) outputs;
             List.iter (function (_, constr, (Lval lv | StartOf lv)) -> operand constr lv | _ -> ()) inputs
           | _ -> ());
          DoChildren
      end in
      visitCilFileSameGlobals visitor !Cilfacade.current_file;
      h)

  let tracked (v: varinfo) = not v.vglob && not v.vaddrof && not (Hashtbl.mem (ResettableLazy.force asm_memory_operands) v.vid)

  type marshal = Dummy.Arg.marshal
  let init marshal =
    ResettableLazy.reset asm_memory_operands;
    Dummy.unmarshal marshal
  let finalize () = Dummy.Arg.marshal ()

  (* The formals and locals of [f]. *)
  let locals (f: fundec) = f.sformals @ f.slocals

  (* Is [f] defined in the analysed program? *)
  let has_definition (f: varinfo) = match Cilfacade.find_varinfo_fundec f with _ -> true | exception Not_found -> false

  let is_aggregate_type t = match unrollType t with TComp _ | TArray _ -> true | _ -> false
  (* Is [(x, o)] the whole of [x], which is not an aggregate? *)
  let is_scalar_var (x: varinfo) o = o = NoOffset && not (is_aggregate_type x.vtype)

  let ptr_or_agg t = match unrollType t with
    | TPtr _ | TComp _ | TArray _ | TBuiltin_va_list _ -> true
    | _ -> false

  let rec passes_union = function
    | NoOffset -> false
    | Field (f, o) -> not f.fcomp.cstruct || passes_union o
    | Index (_, o) -> passes_union o

  (* Does Base invalidate all globals on a call of a function with specification [desc]? *)
  let invalidates_globals (desc: LibraryDesc.t) = List.mem LibraryDesc.InvalidateGlobals desc.attrs

  (** [{#threadret}]. *)
  let threadret_set () = Names.of_name (Name.of_var (Dummy.threadret ()))

  (** [{#unknown}]: also the names of an integer read from memory, which may hold an address. *)
  let unknown_set () = Names.of_name (Name.of_var (Dummy.unknown ()))
  let with_unknown s = Names.join s (unknown_set ())
  let without_unknown s = Names.remove (`Left (Name.of_var (Dummy.unknown ()))) s
  let has_unknown s = Names.mem (`Left (Name.of_var (Dummy.unknown ()))) s
  let name_at v o = Names.of_name (Name.of_offset ~tracked v o)

  let pointee t = match unrollType t with TPtr (t, _) -> t | _ -> voidType
  let is_byte_type t = isVoidType t || Cilfacade.isCharType t

  (* Is pointer [e] the constant null? [isZero] is false for a constant that is cast to a pointer. *)
  let is_null e = isZero (Cil.constFold true (stripCasts e))

  (* Can an object of type [t] hold a pointer to data? Pointers to functions do not count. *)
  let rec holds_pointer t = match unrollType t with
    | TPtr (t, _) -> not (isFunctionType t)
    | TBuiltin_va_list _ -> true
    | TArray (t, _, _) -> holds_pointer t
    | TComp (ci, _) -> List.exists (fun f -> holds_pointer f.ftype) ci.cfields
    | _ -> false

  (* Does offset [o] consist of first members and indices only? *)
  let rec at_start = function
    | `NoOffset -> true
    | `Index (_, o) -> at_start o
    | `Field (f, o) -> (not f.fcomp.cstruct || CilType.Fieldinfo.equal f (List.hd f.fcomp.cfields)) && at_start o

  (* May a pointer that [base] takes for the address of the sub-object [o] of a [t] step over memory that holds pointers?
     A cast from a pointer to a struct gives the address of its first member, in [base] as well, so the address of a first
     member may be that of the struct. *)
  let rec may_step_over_pointers t o =
    at_start o && holds_pointer t || match unrollType t, o with
    | TArray (t, _, _), `Index (_, o) -> may_step_over_pointers t o
    | _, `Index (_, o) -> may_step_over_pointers t o
    | _, `Field (f, o) -> may_step_over_pointers f.ftype o
    | _, `NoOffset -> false

  (* Pointer arithmetic [p ± i] on a character or void pointer with an offset that is constant after folding. *)
  let rec const_byte_arith = function
    | CastE (_, t, e) when isPointerType t && is_byte_type (pointee t) -> const_byte_arith e
    | BinOp ((PlusPI | IndexPI | MinusPI), p, i, _) when is_byte_type (pointee (Cilfacade.typeOf p)) && isConstant (Cil.constFold true i) -> Some p
    | _ -> None

  (* Casts between pointer types removed. *)
  let rec strip_ptr_casts = function
    | CastE (_, t, e) when isPointerType t && isPointerType (Cilfacade.typeOf e) -> strip_ptr_casts e
    | e -> e

  (* The type that pointer [e] points to before the casts and the arithmetic in [e]. *)
  let rec original_target e = match e with
    | CastE (_, t, e) when isPointerType t && isPointerType (Cilfacade.typeOf e) -> original_target e
    | BinOp ((PlusPI | IndexPI | MinusPI), p, _, _) -> original_target p
    | _ -> pointee (Cilfacade.typeOf e)

  (* Is [t] an arithmetic type other than a character type? *)
  let is_number_type t = isArithmeticType t && not (Cilfacade.isCharType t)

  (* Is [t] at least as large as a pointer? *)
  let is_large t = try bitsSizeOf t >= bitsSizeOf voidPtrType with SizeOfError _ -> true

  let rec element_type t = match unrollType t with TArray (t, _, _) -> element_type t | t -> t

  (* Does the cast of pointer [e] with names [n] to pointer type [t] make a pointer to numbers from one to pointers, or the
     converse? If the type of [e] before casts is [void *], the types of the variables in [n] decide. *)
  let mixes_numbers l t e n =
    let target = element_type (pointee t) in
    let to_pointers o = holds_pointer target && is_number_type o || isPointerType target && not (holds_pointer o) in
    let to_numbers o = is_number_type target && holds_pointer o in
    match original_target e with
    | o when isVoidType o ->
      List.exists (fun x ->
          let o = element_type (Name.type_of x) in
          not (isVoidType o) && to_pointers o || to_numbers o && is_private l (Names.of_name x)
        ) (Names.names n)
    | o -> let o = element_type o in to_pointers o || to_numbers o

  (* The type of an object of the variable type [t] that contains [size] bytes at offset [o], or of its elements if it is an
     array: the smallest one that begins at the address, if the bytes fit into the member there, and otherwise the variable.
     If the size or the index in an array of characters is unknown, then the bytes are taken to stay in the array, unless
     its address may be that of the struct around it (see [may_step_over_pointers]). *)
  let copied_type size t o =
    let fits start t = match size with
      | Some n -> (try Z.leq (Z.mul (Z.add start n) (Z.of_int 8)) (Z.of_int (bitsSizeOf t)) with SizeOfError _ -> false)
      | None -> false
    in
    let is_array t = match unrollType t with TArray _ -> true | _ -> false in
    let holds_characters t = match unrollType t with TArray (t, _, _) -> Cilfacade.isCharType t | _ -> false in
    let rec smallest t = match element_type t with
      | TComp ({ cstruct = true; cfields = f :: _; _ }, _) when fits Z.zero f.ftype -> smallest f.ftype
      | t -> t
    in
    (* The member at [o] with the byte in it, if it is known. [None] if arithmetic on a pointer to characters has left the
       object: for an index outside of the array or in an object that is no array. *)
    let rec member t o = match unrollType t, o with
      | _, `NoOffset -> Some (t, Some Z.zero)
      | TArray (e, _, _), `Index (i, `NoOffset) ->
        (match PreValueDomain.IndexDomain.to_int i, bitsSizeOf e / 8, bitsSizeOf t / 8 with
         | Some i, element, array ->
           let start = Z.mul i (Z.of_int element) in
           if Z.sign start < 0 || Z.geq start (Z.of_int array) then None else Some (t, Some start)
         | None, _, _ -> Some (t, None)
         | exception SizeOfError _ -> Some (t, None))
      | TArray (t, _, _), `Index (_, o) -> member t o
      | _, `Index _ -> None
      | _, `Field (f, o) -> member f.ftype o
    in
    match member t o with
    | Some (m, Some start) when fits start m -> if is_array m then element_type m else smallest m
    | Some (m, start) when holds_characters m && not (at_start o) && (Option.is_none size || Option.is_none start && fits Z.zero m) ->
      element_type m
    | _ -> element_type t

  (* Can [memcpy] of [size] bytes from pointer [src] with names [m] to pointer [dest] with names [n] make pointers from numbers,
     or numbers from private pointers? Behind a [void *] a variable has its own type and a new block an unknown one; as
     destination the block is taken to have the type of the source. Behind a pointer to characters a variable also has its
     own type, but a block is taken to hold characters (item 7 in docs/user-guide/assumptions.md). *)
  let copies_as_number man l ~size dest n src m =
    let size = Queries.ID.unlift_opt Queries.ID.I.maximal (man.ask (Queries.EvalInt size)) in
    let own_types n = List.map (fun x -> element_type (Name.type_of x)) (Names.names n) in
    let types e n = match element_type (original_target e) with
      | t when isVoidType t -> (if Names.has_bullet n then [voidType] else []) @ own_types n
      | t when Cilfacade.isCharType t ->
        Queries.AD.fold (fun a ts -> match a with
            | Addr (v, o) when not (man.ask (Queries.IsAllocVar v)) -> copied_type size v.vtype o :: ts
            | UnknownPtr -> t :: own_types n @ ts
            | _ -> t :: ts) (man.ask (Queries.MayPointTo e)) []
      | t -> [t]
    in
    let from_private = is_private l m in
    let converts td ts = not (isVoidType td || Name.same_type td ts) && (holds_pointer td || from_private && (holds_pointer ts || isVoidType ts)) in
    List.exists (fun td -> List.exists (converts td) (types src m)) (types dest n)

  (* Is [lv] reached through a pointer cast from [void *] or [char *]? *)
  let is_untyped = function
    | Mem p, NoOffset -> is_byte_type (original_target p)
    | _ -> false

  (* Is [lv] reached through a pointer cast from a pointer to memory that can hold a pointer? *)
  let is_in_pointers = function
    | Mem p, NoOffset -> holds_pointer (original_target p)
    | _ -> false

  (* names *)

  (** The names of the value of [e] in state [d].

      A number or character in memory may be an address or a byte of one. If its names are known when it is stored,
      they are linked with [#unknown] (see [store_link]), so a number read from memory has only the name [#unknown].
      The exception is memory that may be used for pointers and for numbers: through a union, a pointer cast
      ({!mixes_numbers}, {!is_untyped}, {!is_in_pointers}) or [memcpy]. A pointer to it or read from it also has the
      name [#unknown], and a number read from it also gets the names of a private cell. So does a number as large as a
      pointer that is read through a pointer to numbers, because the pointer may come from a [void *]. *)
  let rec names l d (e: exp): Names.t =
    match e with
    | _ when CilType.Exp.equal e MyCFG.unknown_exp -> unknown_set ()
    | Lval lv -> lval_names l d lv
    | AddrOf lv | StartOf lv ->
      let n = addr_names l d lv in
      if passes_union (snd lv) then with_unknown n else n
    | CastE (_, t, e') ->
      let container_of = if isPointerType t && Cilfacade.isStructOrUnionType (pointee t) then const_byte_arith e' else None in
      (match container_of with
       | Some ptr ->
         (* container_of: an owner name with a path is cut to its variable if the variable has a sub-object
            of the target type anywhere, and kept otherwise, by item 5 of docs/user-guide/assumptions.md (a
            variable is accessed through [T *] only where it has a sub-object of type [T]); byte arithmetic
            cast to any other pointer type is cut to the variable by the [BinOp] case *)
         let typ = pointee t in
         let cut ((_, p) as n) = match p with `NoOffset -> n | _ when Name.var_contains_type ~typ n -> Name.to_var n | _ -> n in
         cut_closed l cut (names l d ptr)
       | None ->
         let from_int = not (ptr_or_agg (Cilfacade.typeOf e')) in
         if isPointerType t && from_int then names_of_address l d e'
         else
           let n = names l d e' in
           if isPointerType t && isPointerType (Cilfacade.typeOf e') && mixes_numbers l t e' n then with_unknown n else n)
    | UnOp (LNot, _, _) -> Names.empty ()
    | UnOp ((Neg | BNot), e', _) -> cut_closed l Name.to_var (names l d e')
    | Real e' | Imag e' -> names l d e'
    | BinOp (MinusPP, p, q, _) when is_null q -> names l d p (* [p - (char * ) 0], as in obstack.h *)
    | BinOp ((Lt | Gt | Le | Ge | Eq | Ne | LAnd | LOr | MinusPP), _, _, _) -> Names.empty ()
    | BinOp ((PlusPI | IndexPI | MinusPI), p, i, _) when is_null p -> names_of_address l d i (* [(char * ) 0 + i] *)
    | BinOp ((PlusPI | IndexPI | MinusPI), p, i, _) ->
      let n = names l d p in
      let typ = pointee (Cilfacade.typeOf p) in
      let moved =
        if is_byte_type typ then cut_closed l Name.to_var n
        else
          (* [p] may point to a struct by a cast from its first member: the step leaves the struct, not the member *)
          let cut n = let n = Name.deref ~typ n in if Name.is_symbolic n then Name.cut_last_index n else Name.to_var n in
          cut_closed l cut n
      in
      Names.join moved (names_of_offset l d i)
    | BinOp (_, a, b, _) ->
      (* integer arithmetic and bit operations: an address moved as an integer may land anywhere in its variable *)
      cut_closed l Name.to_var (Names.join (names l d a) (names l d b))
    | Question (_, a, b, _) -> Names.join (names l d a) (names l d b)
    | Const _ | SizeOf _ | SizeOfE _ | SizeOfStr _ | AlignOf _ | AlignOfE _ | AddrOfLabel _ -> Names.empty ()

  (* The names of the pointer converted from integer [i]. *)
  and names_of_address l d i =
    if isZero (Cil.constFold true i) then Names.empty ()
    else
      let n = names l d i in
      if Names.is_empty n then unknown_set () else n

  (* The names of an integer [i] that is added to a pointer: the pointer may be null and [i] an address. Only known names
     count, because every number that was read from memory has the name [#unknown] (item 7 in
     docs/user-guide/assumptions.md). *)
  and names_of_offset l d i = cut_closed l Name.to_var (without_unknown (names l d i))

  (* The value read from lvalue [lv]. *)
  and lval_names l d ((host, o) as lv) =
    let t = Cilfacade.typeOfLval lv in
    match host with
    | Var x when tracked x ->
      let n = D.find x d in
      if is_scalar_var x o then n
      else if passes_union o then with_unknown n
      else if ptr_or_agg t || has_unknown n then n
      else unknown_set ()
    | _ ->
      let cell = addr_names l d lv in
      if ptr_or_agg t then
        if passes_union o then with_unknown cell else cell
      else if passes_union o || is_untyped lv || is_in_pointers lv || has_unknown cell || (match lv with Mem _, NoOffset -> is_large t | _ -> false) then
        with_unknown (Names.filter (fun e -> is_private l (Names.singleton e)) cell)
      else unknown_set ()

  (* The names of the memory denoted by [lv] (its address). *)
  and addr_names l d (host, o) =
    match host with
    | Var v when isFunctionType v.vtype -> Names.empty ()
    | Var v -> name_at v o
    | Mem p ->
      let rec indices = function
        | NoOffset -> Names.empty ()
        | Field (_, o) -> indices o
        | Index (i, o) -> Names.join (names_of_offset l d i) (indices o)
      in
      Names.join (deref l d p) (indices o)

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

  (** The names linked by a store of a value with names [n] into [lv], which is not a tracked variable: none if
      [n] is empty, and the names of the cell with [n] if [lv] has pointer or aggregate type. For a number:
      - the names of the cell with [n] and [#unknown] if the cell may be read as a pointer later;
      - otherwise [n] with [#unknown], or none if [n] is only [#unknown]. *)
  let store_link man d (lv: lval) (n: Names.t): Names.t =
    if Names.is_empty n then n
    else
      let l = lookup man in
      let cell = addr_names l d lv in
      if ptr_or_agg (Cilfacade.typeOfLval lv) then Names.join cell n
      else
        let known = without_unknown n in
        if has_unknown cell || is_in_pointers lv || is_untyped lv && is_large (Cilfacade.typeOfLval lv) then with_unknown (Names.join cell known)
        else if Names.is_empty known then known
        else with_unknown known

  (** Store a value with names [n] into [lv]; [index] maintains the symbolic indices when [lv] is a tracked
      scalar: [`Assign rval] for an assignment, [`Kill] for a call or library result. *)
  let store man d (lv: lval) (n: Names.t) ~index =
    match lv with
    | Var x, o when tracked x ->
      if is_scalar_var x o then
        let d = D.set x n d in
        match index with `Assign e -> D.index_assigned x e d | `Kill -> D.kill x d
      else if ptr_or_agg (Cilfacade.typeOfLval lv) || passes_union o then D.set x (Names.join (D.find x d) n) d
      else if Names.is_empty (without_unknown n) then d
      else link man d (with_unknown n) (* a named integer in a field or element: not remembered there *)
    | Var _, o when Names.is_fresh n && isPointerType (Cilfacade.typeOfLval lv) && not (passes_union o) ->
      (* A pointer to a new block is stored into one cell. No owner reaches the block yet, so the store connects no two
         names, and the class that [link] adds would connect all names in an array element. A struct is left to [link],
         because it may hold the block twice. *)
      D.promote (addr_names (lookup man) d lv) d
    | _ -> link man d (store_link man d lv n)

  (* [p] without pointer arithmetic and casts between pointer types. *)
  let rec base_pointer = function
    | CastE (_, t, e) when isPointerType t && isPointerType (Cilfacade.typeOf e) -> base_pointer e
    | BinOp ((PlusPI | IndexPI | MinusPI), p, _, _) -> base_pointer p
    | p -> p

  (** The number [rval] was read from shared memory and may be an address or a part of one, as in a byte-wise copy. If the
      memory that is read or the memory that is written is declared to hold pointers, the names of both are linked by its
      store into [lv]. If the memory that is read is not known, as in [c = *p; *q = c], the names in the written variable are
      linked. The address of the first member of a struct may be that of the struct ([may_step_over_pointers]), as in the swap
      of [qsort]; there only a copy to or from other memory that may hold pointers links.

      A pointer is not followed (item 7 in docs/user-guide/assumptions.md) if its bytes are copied between two heap blocks,
      which have no declared type, or by way of a variable or a buffer of numbers. A message says so where they are stored
      into a heap block or into memory that is declared to hold pointers. *)
  let copy_number man d (lv: lval) (rval: exp): D.t =
    let l = lookup man in
    let t = Cilfacade.typeOfLval lv in
    let region lv = addr_names l man.local lv in
    let from_shared_memory () = let n = names l man.local rval in has_unknown n && Names.is_empty (without_unknown n) in
    (* Memory other than [*p] is accessed by its declared type, except for an element of an array of bytes: the address of
       a pointer may have been cast to a pointer to the array. *)
    let rec is_element = function Index (_, o) -> o = NoOffset || is_element o | NoOffset | Field _ -> false in
    let is_in_byte_array = function
      | Mem p, o -> is_element o && Cilfacade.isCharType (element_type (pointee (Cilfacade.typeOf p)))
      | _ -> false
    in
    let targets = function
      | (Mem p, o) as lv when o = NoOffset || is_in_byte_array lv -> man.ask (Queries.MayPointTo p)
      | _ -> Queries.AD.empty ()
    in
    let is_heap v = man.ask (Queries.IsAllocVar v) in
    let holds_pointers lv = Queries.AD.exists (function
        | Addr (v, _) as a -> not (is_heap v) && holds_pointer (Queries.AD.Addr.type_of a)
        | _ -> false) (targets lv)
    in
    let may_hold_pointers lv = Queries.AD.exists (function
        | Addr (v, o) -> not (is_heap v) && may_step_over_pointers v.vtype o
        | _ -> false) (targets lv)
    in
    (* only variables and members that are declared to hold numbers, and string literals *)
    let holds_numbers lv = not (may_hold_pointers lv) && not (Queries.AD.exists (function
        | Addr (v, _) -> is_heap v
        | UnknownPtr -> true
        | _ -> false) (targets lv))
    in
    let is_byte_into_heap () =
      (is_untyped lv || is_in_byte_array lv) && not (is_large t) && Queries.AD.exists (function Addr (v, _) -> is_heap v | UnknownPtr -> true | _ -> false) (targets lv)
    in
    let is_tracked = function Var x, _ -> tracked x | _ -> false in
    let report () =
      (* the stubs of Goblint copy bytes only inside one array *)
      if not (Cil.hasAttribute "goblint_stub" (Node.find_fundec man.node).svar.vattr) then
        M.warn ~category:Unsound "Copy of bytes from memory: if they belong to a pointer, the region analysis does not follow it"
    in
    if ptr_or_agg t || is_tracked lv || not (from_shared_memory ()) then d
    else
      match stripCasts rval with
      | Lval lv' when not (is_tracked lv') && (holds_pointers lv || holds_pointers lv') ->
        let is_buffer = not (holds_pointers lv') && match lv' with
          | Mem _, NoOffset -> Queries.AD.exists (function Addr (v, _) -> not (is_heap v) | UnknownPtr -> true | _ -> false) (targets lv')
          | host, _ -> (match host with Var _ -> true | Mem _ -> false)
        in
        if is_buffer then report ();
        link man d (Names.join (region lv) (region lv'))
      | Lval lv' when not (is_tracked lv') && (may_hold_pointers lv && not (holds_numbers lv') || may_hold_pointers lv' && not (holds_numbers lv)) ->
        link man d (Names.join (region lv) (region lv'))
      | Lval lv' when not (is_tracked lv') ->
        let inside_one_block = match lv, lv' with
          | (Mem p, NoOffset), (Mem q, NoOffset) -> CilType.Exp.equal (base_pointer p) (base_pointer q)
          | _ -> false
        in
        (* the blocks that hang off one pointer are not distinguished *)
        let inside_one_region = match Names.names (region lv) with
          | [x] -> Names.equal (region lv) (region lv') && isPointerType (Name.type_of x)
          | _ -> false
        in
        if may_hold_pointers lv || is_byte_into_heap () && not (inside_one_block || inside_one_region) then report ();
        d
      | _ when holds_pointers lv ->
        report ();
        link man d (cut_closed l Name.to_var (region lv))
      | _ ->
        if may_hold_pointers lv || is_byte_into_heap () then report ();
        d

  let assign man (lv: lval) (rval: exp): D.t =
    let d = man.local in
    let d = store man d lv (names (lookup man) d rval) ~index:(`Assign rval) in
    copy_number man d lv rval

  let branch man (exp: exp) (tv: bool): D.t = man.local
  let body man (f: fundec): D.t = man.local

  (* Callee state [d] with [formals] bound to [actuals]: tracked formals directly, address-taken formals
     through a store; a formal without actual gets [#unknown]; a surplus actual is linked with [#unknown].
     After each step the actuals not yet bound get the promotion of [•] that [d] has undergone, which is
     [D.fresh_in d] because [d] starts from [D.entry ()]. *)
  let rec bind_formals man d formals actuals =
    let promoted d ns = if Names.is_fresh (D.fresh_in d) then ns else List.map (Names.promote (D.fresh_in d)) ns in
    match formals, actuals with
    | x :: fs, n :: ns -> let d = store man d (GoblintCil.var x) n ~index:`Kill in bind_formals man d fs (promoted d ns)
    | x :: fs, [] -> bind_formals man (store man d (GoblintCil.var x) (unknown_set ()) ~index:`Kill) fs []
    | [], n :: ns -> let d = if Names.is_empty n then d else link man d (with_unknown n) in bind_formals man d [] (promoted d ns)
    | [], [] -> d

  let enter man (lval: lval option) fexp (f: fundec) (args: exp list): (D.t * D.t) list =
    let l = lookup man in
    let locals = locals f in
    let actuals = List.map (fun e -> Names.cut_vars locals (names l man.local e)) args in
    [man.local, bind_formals man (D.entry ()) f.sformals actuals]

  let return man (exp: exp option) (f: fundec): D.t =
    let r = match exp with Some e -> names (lookup man) man.local e | None -> Names.empty () in
    let d = D.set_ret r man.local in
    let d =
      if G.flag (man.global (V.thread f.svar)) then link man d (Names.join r (threadret_set ()))
      else d
    in
    let locals = locals f in
    D.make ~vars:(D.M.empty ()) ~ret:(Names.cut_vars locals (D.ret d)) ~fresh_in:(Names.cut_vars locals (D.fresh_in d))

  let combine_env man lval fexp f args fc (au: D.t) f_ask =
    promote_from_callee ~callee_fresh_in:(D.fresh_in au) man.local

  let combine_assign man (lval: lval option) fexp (f: fundec) args fc (au: D.t) (f_ask: Queries.ask): D.t =
    match lval with
    | Some lv -> store man man.local lv (D.ret au) ~index:`Kill
    | None -> man.local

  (* library calls *)

  open Library

  (** Arguments of a call, each with its position (counted from 0). *)
  type arg = int * exp

  let arg_at (args: arg list) i = List.assoc_opt i args

  (** The union of the names of the arguments [args]. *)
  let names_of_args l d (args: arg list) = List.fold_left (fun acc (_, e) -> Names.join acc (names l d e)) (Names.empty ()) args

  let names_of_arg l d = function Some e -> names l d e | None -> Names.empty ()

  let is_pointer_arg ((_, e): arg) = isPointerType (Cilfacade.typeOf e)

  (** What [desc] accesses with [kind] (and [deep], if given), in the order of [LibraryDesc.Accesses.find]:
      the arguments with their positions, and everything else, such as a global or a member of what an
      argument points to, with the position after the last argument. *)
  let accessed (desc: LibraryDesc.t) ~kind ?deep (args: arg list): arg list =
    (* a new expression for each argument, so that physical equality finds its position *)
    let fresh = List.map (fun (i, e) -> (CastE (Internal, Cilfacade.typeOf e, e), (i, e))) args in
    LibraryDesc.Accesses.find desc.accs ~kind ?deep (List.map fst fresh)
    |> List.map (fun e -> Option.value (List.assq_opt e fresh) ~default:(List.length args, e))

  (* The target type of the argument's own type, casts stripped. *)
  let own_target ((_, e): arg) = pointee (Cilfacade.typeOf (stripCasts e))

  (* The pointer type through which [f] writes argument [(i, e)]: the declared type of parameter [i], else
     the argument's own type with casts stripped. *)
  let written_type (f: varinfo) ((i, e): arg) =
    let formal = match unrollType f.vtype with
      | TFun (_, Some formals, _, _) -> List.nth_opt formals i
      | _ -> None
    in
    match formal with
    | Some (_, t, _) -> t
    | None -> Cilfacade.typeOf (stripCasts e)

  (* Arguments whose targets may receive pointers the analysis does not see: written ones whose target
     type can hold a pointer, by the declared parameter type or by the argument's own type with casts
     stripped; a deeply written argument also when its own target type is [void]. *)
  let written_with_pointers (f: varinfo) (desc: LibraryDesc.t) (args: arg list) =
    let typed a = holds_pointer (pointee (written_type f a)) || holds_pointer (own_target a) in
    let deep = List.filter (fun a -> typed a || isVoidType (own_target a)) (accessed desc ~kind:Write ~deep:true args) in
    let shallow = List.filter typed (accessed desc ~kind:Write ~deep:false args) in
    deep @ shallow

  (* Arguments the function only reads whose own target type, casts stripped, can hold a pointer
     ([write(fd, &p, sizeof p)]): the bytes of a pointer leave the analysed code. *)
  let read_with_pointers (desc: LibraryDesc.t) (args: arg list) =
    let written = List.map fst (accessed desc ~kind:Write args) in
    List.filter (fun ((i, _) as a) -> not (List.mem i written) && holds_pointer (own_target a)) (accessed desc ~kind:Read args)

  (* The cell a function of [stores_through] stores into through argument [e]. *)
  let stored_cell e: lval = (Mem (strip_ptr_casts e), NoOffset)

  (** The names that escape to code that is not analysed, to be linked with [#unknown]: for a function
      without specification, the names of all arguments; otherwise the names of the argument the function
      keeps ([Globalize], [keeps_arg]) and, for an [Unknown] special, the memory reached by the
      arguments of [written_with_pointers] and [read_with_pointers] other than the [T **] arguments of
      [writes_arg_through]. For a function of [stores_through] the arguments it only reads are left out:
      they are the stored value, which [store_through] stores; so are its target and its [back] argument
      when they point to a cell of pointer or aggregate type, which [store_through] links with the value
      stored into it. *)
  let escaping_names l d (f: varinfo) (desc: LibraryDesc.t) special ~specified (args: arg list) =
    if not specified then names_of_args l d args
    else
      let kept = match special, keeps_arg.find f.vname with
        | LibraryDesc.Globalize e, _ -> names l d e
        | _, Some i -> names_of_arg l d (arg_at args i)
        | _, None -> Names.empty ()
      in
      (* the memory a buffer argument reaches; an aggregate passed by value: the pointers it holds *)
      let buffer (_, e) = if isPointerType (Cilfacade.typeOf e) then access_names l d e else names l d e in
      let buffers args = List.fold_left (fun acc a -> Names.join acc (buffer a)) (Names.empty ()) args in
      let accessed = match special with
        | Unknown when Option.is_some (stores_through.find f.vname) ->
          let { back; _ } = Option.get (stores_through.find f.vname) in
          let stored (i, e) = (i = 0 || Some i = back) && ptr_or_agg (Cilfacade.typeOfLval (stored_cell e)) in
          buffers (List.filter (fun a -> not (stored a)) (written_with_pointers f desc args))
        | Unknown ->
          let through = Option.value ~default:[] (writes_arg_through.find f.vname) in
          let mine (i, _) = not (List.mem i through) in
          buffers (List.filter mine (written_with_pointers f desc args @ read_with_pointers desc args))
        | _ -> Names.empty ()
      in
      Names.join kept accessed

  (** For a function of [writes_arg_through] with an [Unknown] special: link the memory its [T **]
      arguments point to with the names of its other pointer arguments. *)
  let link_written_through man l d (f: varinfo) special ~specified (args: arg list) =
    match writes_arg_through.find f.vname, special with
    | Some is, LibraryDesc.Unknown when specified ->
      let through = List.filter_map (fun i -> Option.map (fun e -> (i, e)) (arg_at args i)) is in
      let target = List.fold_left (fun acc (_, e) -> Names.join acc (access_names l d e)) (Names.empty ()) through in
      if Names.is_empty target then d
      else
        let others = List.filter (fun ((i, _) as a) -> is_pointer_arg a && not (List.mem i is)) args in
        link man d (Names.join target (names_of_args l d others))
    | _ -> d

  (** For a function of [stores_through] with an [Unknown] special: [old = *arg0; *arg0 = value;
      *back = old]. The state after the store, and [Some old] if the function returns [old]; [old] gets
      the promotion of [•] that the store into argument 0 performs. *)
  let store_through man l d (f: varinfo) special ~specified (args: arg list) =
    match stores_through.find f.vname, special with
    | Some { value; returns_old; back }, LibraryDesc.Unknown when specified ->
      (match arg_at args 0 with
       | Some target ->
         let target = stored_cell target in
         let through e = lval_names l d (stored_cell e) in
         let value = match value with
           | Val i -> names_of_arg l d (arg_at args i)
           | Ptr i -> Option.fold ~none:(Names.empty ()) ~some:through (arg_at args i)
         in
         let old = lval_names l d target in
         (* [target] is a cell in memory, not a tracked variable: the store is the link of [linked] *)
         let linked = store_link man d target value in
         let d = link man d linked in
         let old = match promotion linked with Some o -> Names.promote o old | None -> old in
         let d = match Option.bind back (arg_at args) with
           | Some e -> store man d (stored_cell e) old ~index:`Kill
           | None -> d
         in
         (d, if returns_old then Some old else None)
       | None -> (d, None))
    | _ -> (d, None)

  (** The links of [Memcpy] (destination with source, cut to their variables), of a thread join (the
      memory the result pointer points to with [#threadret]) and of a thread exit (the result with
      [#threadret]). *)
  let special_links man l d (special: LibraryDesc.special) =
    match special with
    | Memcpy { dest; src; n = size } ->
      let n = names l d dest and m = names l d src in
      let both = cut_closed l Name.to_var (Names.join n m) in
      link man d (if copies_as_number man l ~size dest n src m then with_unknown both else both)
    | ThreadJoin { ret_var; _ } when not (isZero (Cil.constFold true ret_var)) ->
      link man d (Names.join (deref l d ret_var) (threadret_set ()))
    | ThreadExit { ret_val } -> link man d (Names.join (names l d ret_val) (threadret_set ()))
    | _ -> d

  (** The names of the result of a library call stored into [lv]: by the special,
      the old value of [store_through] ([old]) or [returns_arg]; else [{#unknown}] for a function without
      specification or of [returns_library] and for a number, and otherwise the names of all pointer arguments
      with [#unknown]. *)
  let returned_names l d (f: varinfo) special ~specified ~old (lv: lval) (args: arg list) =
    let source = function
      | Arg i -> names_of_arg l d (arg_at args i)
      | Past i -> cut_closed l Name.to_var (names_of_arg l d (arg_at args i))
      | Deref i -> (match arg_at args i with Some e -> lval_names l d (Mem e, NoOffset) | None -> Names.empty ())
      | Or_new i -> (match arg_at args i with Some e when not (isZero (Cil.constFold true e)) -> names l d e | _ -> unknown_set ())
    in
    let returned = match (special: LibraryDesc.special) with
      | Memcpy { dest; _ } when mem advances_dest f.vname -> Some (cut_closed l Name.to_var (names l d dest))
      | Memcpy { dest; _ } | Memset { dest; _ } | Strcpy { dest; _ } | Strcat { dest; _ } -> Some (names l d dest)
      | Strstr { haystack; _ } -> Some (names l d haystack)
      | Identity e -> Some (names l d e)
      | _ when Option.is_some old -> old
      | _ when specified ->
        Option.map (List.fold_left (fun acc s -> Names.join acc (source s)) (Names.empty ())) (returns_arg.find f.vname)
      | _ -> None
    in
    match returned with
    | Some n -> n
    | None when not specified -> unknown_set ()
    | None when not (ptr_or_agg (Cilfacade.typeOfLval lv)) || mem returns_library f.vname -> unknown_set ()
    | None -> with_unknown (names_of_args l d (List.filter is_pointer_arg args)) (* it may point into any pointer argument *)

  (** The destination [&x] of [__builtin_va_arg] with tracked [x] gets [{#unknown}]: CIL passes it as the last
      argument without marking [x] address-taken. *)
  let va_arg_destination man d (args: arg list) =
    List.fold_left (fun d (_, e) -> match stripCasts e with
        | AddrOf ((Var x, _) as lv) when tracked x -> store man d lv (unknown_set ()) ~index:`Kill
        | _ -> d) d args

  (** Memory that is used for pointers and for numbers (see [names]) is linked with [#unknown] if a library function gets a
      pointer to numbers in it: the function may return or copy a pointer as a number. *)
  let link_mixed man l d (args: arg list) =
    let rec to_number e = is_number_type (pointee (Cilfacade.typeOf e)) || match e with CastE (_, _, e) -> to_number e | _ -> false in
    List.fold_left (fun d (_, e) -> let n = names l d e in if to_number e && has_unknown n then link man d n else d) d args

  (** Library calls other than allocation, by the function's specification. *)
  let library_call man d (lval: lval option) (f: varinfo) (desc: LibraryDesc.t) (args: exp list): D.t =
    let l = lookup man in
    let specified = LibraryFunctions.is_specified f in
    let special = desc.special args in
    let args = List.mapi (fun i e -> (i, e)) args in
    if invalidates_globals desc then set_havoc man;
    let escaping = escaping_names l d f desc special ~specified args in
    let d = if Names.is_empty escaping then d else link man d (with_unknown escaping) in
    let d = link_written_through man l d f special ~specified args in
    let (d, old) = store_through man l d f special ~specified args in
    let d = special_links man l d special in
    let d = link_mixed man l d (List.filter is_pointer_arg args) in
    let d = va_arg_destination man d args in
    match lval with
    | None -> d
    | Some lv when specified && mem returns_copy f.vname ->
      (* new memory: [•] in a tracked variable; any other cell needs nothing, as for allocation *)
      (match lv with
       | Var x, _ when tracked x -> store man d lv (Names.fresh ()) ~index:`Kill
       | _ -> d)
    | Some lv ->
      store man d lv (returned_names l d f special ~specified ~old lv args) ~index:`Kill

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

  (* Inline assembly: inputs with names are linked with [#unknown], outputs are assigned [{#unknown}]. An output
     with constraint "+" is also an input, and so is the address of an operand that may be in memory. *)
  let asm man =
    match man.edge with
    | MyCFG.ASM (_, outs, ins) ->
      let address constr lv = if allows_memory constr then [AddrOf lv] else [] in
      let inputs =
        List.concat_map (fun (_, constr, lv) -> (if String.contains constr '+' then [Lval lv] else []) @ address constr lv) outs
        @ List.concat_map (fun (_, constr, e) -> e :: match e with Lval lv -> address constr lv | _ -> []) ins
      in
      let n = List.fold_left (fun acc e -> Names.join acc (names (lookup man) man.local e)) (Names.empty ()) inputs in
      let d = if Names.is_empty n then man.local else link man man.local (with_unknown n) in
      List.fold_left (fun d (_, _, lv) -> store man d lv (unknown_set ()) ~index:`Kill) d outs
    | _ -> man.local

  (* The value given to [longjmp] is assigned to the result of [setjmp]. *)
  let event man (e: Events.t) oman = match e with
    | Longjmped { lval = Some lv } -> store man man.local lv (unknown_set ()) ~index:`Kill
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
    if has_definition f then link man man.local (Names.join a (Names.of_name (Name.of_var (Dummy.arg f))))
    else (
      (* a thread running code that is not analysed: as a call without definition *)
      if invalidates_globals (LibraryFunctions.find ~nowarn:true f) then set_havoc man;
      link man man.local (with_unknown a)
    )

  (* answers *)

  let query man (type a) (q: a Queries.t): a Queries.result =
    match q with
    | Queries.Regions e ->
      let l = lookup man in
      Queries.LS.of_list (regions l (access_names l man.local e))
    | _ -> Queries.Result.top q

  (** What the library call of the current edge makes of [•]: [{•}] if it publishes no new block. The result is not stored
      yet. *)
  let published_by_call man (e: exp) (args: exp list): Names.t =
    let functions e = match e with
      | Lval (Var f, NoOffset) | AddrOf (Var f, NoOffset) | StartOf (Var f, NoOffset) -> [f]
      | _ ->
        let ad = man.ask (Queries.EvalFunvar e) in
        (if Queries.AD.mem UnknownPtr ad then [dummyFunDec.svar] else []) @ Queries.AD.to_var_may ad
    in
    (* the transfer functions, only for the local state: the edge itself makes their contributions to the partition *)
    let man = { man with local = D.set_fresh_in (Names.fresh ()) man.local; sideg = (fun _ _ -> ()) } in
    let after f =
      let man = { man with local = special man None f args } in
      match (LibraryFunctions.find ~nowarn:true f).special args with
      | ThreadCreate { start_routine; arg; _ } -> List.map (fun f -> threadspawn man ~multiple:false None f [arg] man) (functions start_routine)
      | _ -> [man.local]
    in
    List.filter (fun f -> not (has_definition f) || LibraryFunctions.use_special f.vname) (functions e)
    |> List.concat_map after
    |> List.fold_left (fun acc d -> Names.join acc (D.fresh_in d)) (Names.fresh ())

  (* Does the current edge evaluate the access to [exp] before it calls a function? So it reads the arguments. What
     the function accesses through its arguments, the result and the address of the result may come after the function
     has published a block. *)
  let precedes_call (lval: lval option) (args: exp list) (kind: AccessKind.t) exp =
    let reads e = let r = ref [] in Access.distribute_access_exp (fun e -> r := e :: !r) e; !r in
    let mem = List.exists (CilType.Exp.equal exp) in
    kind = Read && not (mem args) && not (Option.fold ~none:false ~some:(fun lv -> mem (reads (AddrOf lv))) lval) && mem (List.concat_map reads args)

  let access man (a: Queries.access): A.t =
    match a with
    | Memory { exp; var_opt = Some v; kind } when man.ask (Queries.IsAllocVar v) ->
      let l = lookup man in
      let n = access_names l man.local exp in
      let n = match man.edge with
        | MyCFG.Proc (lval, e, args) when Names.has_bullet n && not (precedes_call lval args kind exp) ->
          Names.promote (published_by_call man e args) n
        | _ -> n
      in
      classify l n
    | _ -> A.NoOpinion
end

let _ =
  MCP.register_analysis (module Spec : MCPSpec)
