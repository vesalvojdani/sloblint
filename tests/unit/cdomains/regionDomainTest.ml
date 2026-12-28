open Goblint_lib
open OUnit2
open GoblintCil
open RegionDomain

let () = Cilfacade.init ()

let list_head = mkCompInfo true "list_head" (fun c ->
    [("next", TPtr (TComp (c, []), []), None, [], locUnknown);
     ("prev", TPtr (TComp (c, []), []), None, [], locUnknown)]) []
let list_head_t = TComp (list_head, [])
let s_ci = mkCompInfo true "s" (fun _ ->
    [("datum", intType, None, [], locUnknown); ("list", list_head_t, None, [], locUnknown)]) []
let s_t = TComp (s_ci, [])
let cache = mkCompInfo true "cache" (fun _ ->
    [("slot", TArray (list_head_t, Some (integer 10), []), None, [], locUnknown);
     ("m", TArray (intType, Some (integer 10), []), None, [], locUnknown)]) []
let u_ci = mkCompInfo false "u" (fun _ -> [("a", intType, None, [], locUnknown); ("b", intType, None, [], locUnknown)]) []
let w_ci = mkCompInfo true "w" (fun _ ->
    [("f", intPtrType, None, [], locUnknown); ("h", intPtrType, None, [], locUnknown);
     ("uf", TComp (u_ci, []), None, [], locUnknown)]) []

let fld ci n = getCompField ci n
let slot = fld cache "slot"
let m = fld cache "m"

let c = makeGlobalVar "c" (TComp (cache, []))
let g = makeGlobalVar "g" (TComp (w_ci, []))
let h = makeGlobalVar "h" intPtrType
let gs = makeGlobalVar "gs" s_t
let i = makeVarinfo false "i" intType
let j = makeVarinfo false "j" intType
let p = makeVarinfo false "p" voidPtrType
let q = makeVarinfo false "q" voidPtrType
let l = let v = makeVarinfo false "l" intPtrType in v.vaddrof <- true; v

let tracked v = not v.vglob && not v.vaddrof
let name v o = Name.of_offset ~tracked v o
let c_slot e = name c (Field (slot, Index (e, NoOffset)))
let c_slot_family = (c, `Field (slot, `NoOffset))
let ns l = Names.of_list (List.map (fun n -> `Left n) l)
let nsb l = Names.add Names.bullet (ns l)
let unknown () = Name.of_var (Dummy.unknown ())

let eq_name = assert_equal ~cmp:Name.equal ~printer:Name.show
let eq_names = assert_equal ~cmp:Names.equal ~printer:Names.show
let eq_answer = assert_equal ~cmp:Answer.equal ~printer:Answer.show

let test_canonical _ =
  eq_name (c, `Field (slot, `Index (Lval (var i), `NoOffset)))
    (name c (Field (slot, Index (Lval (var i), Field (fld list_head "next", NoOffset)))));
  eq_name (g, `Field (fld w_ci "uf", `NoOffset)) (name g (Field (fld w_ci "uf", Field (fld u_ci "a", NoOffset))));
  eq_name c_slot_family (name c (Field (slot, Index (Lval (Mem (Lval (var p)), NoOffset), NoOffset))));
  eq_name c_slot_family (c_slot (Lval (var h)));
  eq_name c_slot_family (c_slot (Lval (var l)));
  eq_name (c, `Field (slot, `Index (BinOp (PlusA, Lval (var i), one, intType), `NoOffset)))
    (c_slot (BinOp (PlusA, Lval (var i), one, intType)));
  eq_name (g, `Field (fld w_ci "f", `NoOffset)) (name g (Field (fld w_ci "f", NoOffset)))

let test_overlap_join _ =
  let ci = c_slot (Lval (var i)) and cj = c_slot (Lval (var j)) in
  assert_bool "index/index" (Name.overlap ci cj);
  assert_bool "prefix" (Name.overlap ci (Name.of_var c));
  assert_bool "fields" (not (Name.overlap c_slot_family (c, `Field (m, `NoOffset))));
  assert_bool "variables" (not (Name.overlap ci (Name.of_var g)));
  assert_bool "shape mismatch" (Name.overlap (c, `Index (zero, `NoOffset)) c_slot_family);
  eq_name c_slot_family (Name.join ci cj);
  eq_name ci (Name.join ci ci);
  assert_bool "leq" (Name.leq ci c_slot_family && not (Name.leq c_slot_family ci))

let test_set_join _ =
  let ci = c_slot (Lval (var i)) and cj = c_slot (Lval (var j)) in
  let s = Names.join (ns [ci]) (nsb [cj; Name.of_var h]) in
  eq_names (nsb [c_slot_family; Name.of_var h]) s;
  assert_bool "leq" (Names.leq (ns [ci]) s && not (Names.leq s (ns [ci])));
  eq_names (ns [Name.of_var c]) (Names.join (ns [ci; (c, `Field (m, `NoOffset))]) (ns [Name.of_var c]));
  assert_bool "bullet" (Names.has_bullet s && not (Names.has_bullet (Names.remove_bullet s)))

let gf = (g, `Field (fld w_ci "f", `NoOffset))
let gh = (g, `Field (fld w_ci "h", `NoOffset))
(* Lookup in one partition [p]: the classes with a name of [v]. *)
let lk ?(havoc = false) p = {
  find = (fun v -> Part.filter (fun c -> List.exists (Basetype.Variables.equal v) (owners c)) p);
  havoc = (fun () -> havoc);
}

(* Lookup in per-variable unknowns, as the analysis stores them: each class added to the unknown of each of
   its owners. *)
let stored classes =
  let tbl = Hashtbl.create 8 in
  List.iter (fun c -> List.iter (fun v ->
      Hashtbl.replace tbl v.vid (Part.add c (Option.value ~default:(Part.empty ()) (Hashtbl.find_opt tbl v.vid)))) (owners c)) classes;
  { find = (fun v -> Option.value ~default:(Part.empty ()) (Hashtbl.find_opt tbl v.vid)); havoc = (fun () -> false) }

let test_partition _ =
  let pa = Part.add (ns [gf; Name.of_var h]) (Part.add (ns [gh; Name.of_var gs]) (Part.empty ())) in
  assert_equal ~printer:string_of_int 2 (Part.cardinal pa);
  eq_names (ns [Name.of_var g; Name.of_var h; Name.of_var gs]) (closure (lk pa).find (ns [Name.of_var g]));
  eq_names (nsb [gf; Name.of_var h]) (closure (lk pa).find (nsb [gf]));
  eq_names (ns [Name.of_var c]) (closure (lk pa).find (ns [Name.of_var c]));
  let pb = Part.add (ns [Name.of_var g]) pa in
  assert_equal ~printer:string_of_int 1 (Part.cardinal pb);
  assert_bool "leq" (Part.leq pa pb && not (Part.leq pb pa));
  eq_names (nsb [Name.of_var g; Name.of_var h; Name.of_var gs]) (closure (lk pb).find (nsb [gf]));
  eq_names (nsb [gf; Name.of_var h]) (closure (lk pa).find (nsb [gf]));
  eq_names (ns [Name.of_var c]) (closure (lk pb).find (ns [Name.of_var c]));
  assert_bool "join" (Part.equal pb (Part.join pa (Part.add (ns [Name.of_var g]) (Part.empty ()))))

let test_unknown_no_connect _ =
  (* {g.f, #unknown} and {h, #unknown}: #unknown has no unknown, so the classes stay apart, yet every
     closure reaching either holds #unknown *)
  let l = stored [ns [gf; unknown ()]; ns [Name.of_var h; unknown ()]] in
  eq_names (ns [gf; unknown ()]) (closure l.find (ns [gf]));
  eq_names (ns [Name.of_var h; unknown ()]) (closure l.find (ns [Name.of_var h]));
  assert_bool "top" (is_top l (ns [gf]) && is_top l (ns [Name.of_var h]));
  eq_names (ns [gh]) (closure l.find (ns [gh]));
  eq_names (ns [unknown ()]) (closure l.find (ns [unknown ()]));
  assert_equal ~printer:string_of_int 0 (List.length (owners (ns [unknown ()])))

let test_merge_stages _ =
  (* {g,h} at g, {g,h,gs} at h, {h,gs} at gs: the closure from any name is that in the joined partition *)
  let cg = ns [Name.of_var g; Name.of_var h] and ch = ns [Name.of_var g; Name.of_var h; Name.of_var gs]
  and cs = ns [Name.of_var h; Name.of_var gs] in
  let tbl v = if v == g then Part.singleton cg else if v == h then Part.singleton ch else if v == gs then Part.singleton cs else Part.empty () in
  let joined = lk (Part.add cg (Part.add ch (Part.add cs (Part.empty ())))) in
  List.iter (fun s -> eq_names (closure joined.find s) (closure tbl s))
    [ns [Name.of_var gs]; ns [gf]; nsb [Name.of_var h]; ns [Name.of_var c]];
  eq_names ch (closure tbl (ns [Name.of_var gs]))

(* [closure] joins every class once. Its definition: join every class that overlaps a name, until nothing changes. *)
let test_closure_definition _ =
  let definition find s =
    let step s = Names.fold (fun e acc -> match e with
        | `Left ((v, _) as n) when not (is_unknown v) ->
          Part.fold (fun c acc -> if Names.exists (Elt.overlap e) c then Names.join (Names.instance n c) acc else acc) (find v) acc
        | _ -> acc) s s
    in
    let rec fix s = let s' = step s in if Names.equal s s' then s else fix s' in
    fix s
  in
  let elem = mkCompInfo true "elem" (fun _ -> [("x", intPtrType, None, [], locUnknown); ("y", TArray (intPtrType, Some (integer 4), []), None, [], locUnknown);
                                               ("z", TArray (intPtrType, Some (integer 4), []), None, [], locUnknown)]) [] in
  let global k = makeGlobalVar (Printf.sprintf "a%d" k) (TArray (TComp (elem, []), Some (integer 4), [])) in
  let paths = [NoOffset; Field (fld elem "x", NoOffset); Field (fld elem "y", NoOffset); Field (fld elem "y", Index (zero, NoOffset)); Field (fld elem "y", Index (Lval (var i), NoOffset)); Field (fld elem "z", Index (zero, NoOffset))] in
  let structs = List.init 3 (fun k -> makeGlobalVar (Printf.sprintf "s%d" k) (TComp (elem, []))) in
  let names = Array.of_list (unknown ()
                             :: List.concat_map (fun v -> List.map (name v) paths) structs
                             @ List.concat_map (fun v -> List.concat_map (fun e -> List.map (fun o -> name v (Index (e, o))) paths) [zero; one; Lval (var i)]) (List.init 3 global)) in
  let rand = Random.State.make [|76|] in
  let some_names k = ns (List.init (1 + Random.State.int rand k) (fun _ -> names.(Random.State.int rand (Array.length names)))) in
  let to_class s = match Names.one_symbolic s with Some n -> Names.element_class n | None -> Some (Names.map_names Name.cut_first_index s) in
  for _ = 1 to 5000 do
    let find = (stored (List.filter_map (fun _ -> to_class (some_names 3)) (List.init (Random.State.int rand 8) Fun.id))).find in
    let s = some_names 3 in
    eq_names (definition find s) (closure find s)
  done

let d0 = D.set q (nsb [Name.of_var l]) (D.set p (Names.fresh ()) (D.entry ()))

let class_is c = function Some c' -> Names.equal c c' | None -> false

let test_link _ =
  let check_nothing s =
    let (gc, d) = link d0 s in
    assert_bool "no contribution" (Option.is_none gc); assert_bool "same state" (D.equal d d0) in
  check_nothing (Names.empty ());
  check_nothing (Names.fresh ());
  check_nothing (ns [c_slot (Lval (var i))]);
  (* [link] promotes [•] *)
  let (gc, d) = link d0 (nsb [Name.of_var h]) in
  eq_names (ns [Name.of_var h]) (D.find p d);
  eq_names (ns [Name.of_var l; Name.of_var h]) (D.find q d);
  eq_names (ns [Name.of_var h]) (D.fresh_in d);
  assert_bool "class" (class_is (ns [Name.of_var h]) gc);
  (* a single index-free name is a class of its own *)
  assert_bool "single" (class_is (ns [gf]) (fst (link d0 (ns [gf]))));
  (* promoted to the set itself, not to its closure; same closure *)
  let la = lk (Part.singleton (ns [Name.of_var h; gf])) in
  let (_, d) = link d0 (nsb [Name.of_var h]) in
  eq_names (closure la.find (ns [Name.of_var h])) (closure la.find (D.find p d));
  (* bullet with one symbolic name: promoted, not added *)
  let (gc, d) = link d0 (nsb [c_slot (Lval (var i))]) in
  eq_names (ns [c_slot (Lval (var i))]) (D.find p d);
  assert_bool "not added" (Option.is_none gc);
  (* two indexed names of one array collapse to the family *)
  let (gc, _) = link d0 (ns [c_slot (Lval (var i)); c_slot (Lval (var j))]) in
  assert_bool "family" (class_is (ns [c_slot_family]) gc);
  (* indexed name with another name: cut before the first index *)
  let (gc, _) = link d0 (ns [c_slot (Lval (var i)); Name.of_var h]) in
  assert_bool "cut" (class_is (ns [c_slot_family; Name.of_var h]) gc);
  (* #unknown *)
  let (gc, d) = link d0 (nsb [unknown ()]) in
  eq_names (ns [unknown ()]) (D.find p d);
  assert_bool "no owner" (match gc with Some c -> owners c = [] | None -> false);
  assert_bool "top" (is_top (lk (Part.empty ())) (D.find p d));
  assert_bool "top via class" (is_top (stored [ns [unknown (); Name.of_var h]]) (ns [Name.of_var h]))

let test_private_top _ =
  let g0 = lk (Part.empty ()) in
  assert_bool "private" (is_private g0 (nsb [Name.of_var l]));
  let g1 = lk (Part.singleton (ns [Name.of_var l; Name.of_var h])) in
  assert_bool "not private" (not (is_private g1 (ns [Name.of_var l])));
  let gh = lk ~havoc:true (Part.empty ()) in
  assert_bool "havoc top" (is_top gh (ns [Name.of_var h]));
  assert_bool "havoc fresh" (not (is_top gh (Names.fresh ())));
  assert_bool "havoc private" (not (is_top gh (ns [Name.of_var l])));
  assert_bool "no havoc" (not (is_top g0 (ns [Name.of_var h])))

let test_classify _ =
  let g0 = lk (Part.empty ()) in
  eq_answer NoOpinion (classify g0 (Names.empty ()));
  eq_answer Fresh (classify g0 (Names.fresh ()));
  eq_answer Fresh (classify g0 (nsb [Name.of_var l]));
  eq_answer NoOpinion (classify g0 (ns [unknown ()]));
  let k = classify g0 (nsb [c_slot (Lval (var i))]) in
  eq_answer (Known (ns [Name.drop_indices (c_slot (Lval (var i)))])) k;
  let km = classify g0 (ns [(c, `Field (m, `NoOffset))]) in
  assert_bool "disjoint fields" (not (Answer.may_race k km));
  assert_bool "same" (Answer.may_race k (classify g0 (ns [c_slot (Lval (var j))])));
  assert_bool "fresh" (not (Answer.may_race Fresh NoOpinion));
  assert_bool "no opinion" (Answer.may_race NoOpinion k);
  let eq_list = assert_equal ~cmp:(List.equal Name.equal) ~printer:(fun l -> String.concat ", " (List.map Name.show l)) in
  eq_list [c_slot (Lval (var i))] (regions g0 (ns [c_slot (Lval (var i))]));
  eq_list [] (regions g0 (Names.fresh ()))

let test_confined _ =
  let local n = let v = makeVarinfo false n (TComp (w_ci, [])) in v.vaddrof <- true; v in
  let member v f: Name.t = (v, `Field (fld w_ci f, `NoOffset)) in
  let (x, y) = (local "x", local "y") in
  let x_f = ns [member x "f"] in
  let known = Answer.Known x_f in
  eq_answer Fresh (classify (stored []) x_f);
  eq_answer Fresh (classify (stored [ns [member x "h"; member y "h"]]) x_f);
  (* another member of x is shared: directly, by way of another member of y, with code that is not analysed *)
  eq_answer known (classify (stored [ns [member x "h"; Name.of_var h]]) x_f);
  eq_answer known (classify (stored [ns [member x "h"; member y "h"]; ns [member y "f"; Name.of_var h]]) x_f);
  eq_answer known (classify (stored [ns [member x "h"; unknown ()]]) x_f);
  assert_bool "havoc" (is_top { (stored [ns [member x "h"; Name.of_var h]]) with havoc = (fun () -> true) } x_f);
  (* every activation has its own x: its name is not given to other analyses *)
  assert_equal [] (regions (stored [ns [member x "h"; Name.of_var h]]) x_f)

let test_index _ =
  let d = D.set p (ns [c_slot (Lval (var i))]) (D.entry ()) in
  let inc = BinOp (PlusA, Lval (var i), one, intType) in
  eq_names (ns [c_slot (BinOp (MinusA, Lval (var i), one, intType))]) (D.find p (D.index_assigned i inc d));
  eq_names (ns [c_slot (Lval (var i))]) (D.find p (D.index_assigned i (Lval (var i)) d));
  eq_names (ns [c_slot_family]) (D.find p (D.index_assigned i zero d));
  eq_names (ns [c_slot (Lval (var i))]) (D.find p (D.index_assigned j zero d));
  eq_names (ns [c_slot_family]) (Names.cut_vars [j; i] (ns [c_slot (Lval (var i))]));
  (* combine *)
  let dc = promote_from_callee ~callee_fresh_in:(ns [Name.of_var h]) d0 in
  eq_names (ns [Name.of_var h]) (D.find p dc);
  assert_bool "unchanged" (D.equal d0 (promote_from_callee ~callee_fresh_in:(Names.fresh ()) d0))

let dev_ci = mkCompInfo true "dev" (fun _ ->
    [("w", list_head_t, None, [], locUnknown); ("buf", intPtrType, None, [], locUnknown)]) []
let dev_t = TComp (dev_ci, [])
let d_var = makeGlobalVar "d" dev_t
let gw = makeGlobalVar "gw" (TPtr (list_head_t, []))
let ev = makeGlobalVar "ev" voidType (* GNU C: extern void ev; *)

let test_deref _ =
  let gs_list = (gs, `Field (fld s_ci "list", `NoOffset)) in
  eq_name (Name.of_var gs) (Name.deref ~typ:s_t gs_list);
  eq_name gs_list (Name.deref ~typ:list_head_t gs_list);
  eq_name (Name.of_var gs) (Name.deref ~typ:charType gs_list);
  (* a name without a path stays *)
  eq_name (Name.of_var gs) (Name.deref ~typ:intType (Name.of_var gs));
  eq_name (Name.of_var gw) (Name.deref ~typ:dev_t (Name.of_var gw));
  let ci = c_slot (Lval (var i)) in
  eq_name ci (Name.deref ~typ:list_head_t ci);
  (* no prefix of the type: kept, by item 5 of docs/user-guide/assumptions.md *)
  eq_name ci (Name.deref ~typ:s_t ci);
  eq_name (unknown ()) (Name.deref ~typ:s_t (unknown ()))

let test_deref_closure _ =
  (* gw = &d.w links {gw, d.w}; a pointer loaded from gw and cast to struct dev * reaches d *)
  let d_w = (d_var, `Field (fld dev_ci "w", `NoOffset)) in
  let gc = lk (Part.singleton (ns [Name.of_var gw; d_w])) in
  let r = deref gc ~typ:dev_t (ns [Name.of_var gw]) in
  assert_bool "covers d" (Names.leq (ns [Name.of_var d_var]) r);
  assert_bool "overlaps d.buf" (Names.overlaps (closure gc.find r) (ns [(d_var, `Field (fld dev_ci "buf", `NoOffset))]));
  (* at the member's own type nothing is cut *)
  eq_names (ns [Name.of_var gw]) (deref gc ~typ:list_head_t (ns [Name.of_var gw]));
  eq_names (ns [Name.of_var gw]) (deref (lk (Part.empty ())) ~typ:dev_t (ns [Name.of_var gw]))

let test_cut_closed _ =
  (* g.f = &d.w links {g.f, d.w}; a pointer loaded from g.f has the name g.f, and arithmetic cut to the
     variable reaches all of d *)
  let gf = (g, `Field (fld w_ci "f", `NoOffset)) in
  let d_w = (d_var, `Field (fld dev_ci "w", `NoOffset)) in
  let gc = lk (Part.singleton (ns [gf; d_w])) in
  let r = cut_closed gc Name.to_var (ns [gf]) in
  eq_names (ns [Name.of_var g; Name.of_var d_var]) r;
  assert_bool "overlaps d.buf" (Names.overlaps (closure gc.find r) (ns [(d_var, `Field (fld dev_ci "buf", `NoOffset))]));
  (* sets with equal closures give results with equal closures *)
  let s2 = ns [gf; d_w] in
  eq_names (closure gc.find (ns [gf])) (closure gc.find s2);
  eq_names (closure gc.find r) (closure gc.find (cut_closed gc Name.to_var s2));
  (* [•] is kept; a set without names is returned as it is *)
  eq_names (nsb [Name.of_var g; Name.of_var d_var]) (cut_closed gc Name.to_var (nsb [gf]));
  eq_names (Names.fresh ()) (cut_closed gc Name.to_var (Names.fresh ()));
  (* a cut that changes nothing *)
  eq_names (ns [gf]) (cut_closed gc Fun.id (ns [gf]))

let test_contains _ =
  assert_bool "field" (Name.var_contains_type ~typ:list_head_t (Name.of_var d_var));
  assert_bool "whole" (Name.var_contains_type ~typ:dev_t (Name.of_var d_var));
  assert_bool "array element" (Name.var_contains_type ~typ:list_head_t (Name.of_var c));
  assert_bool "nested" (Name.var_contains_type ~typ:list_head_t (Name.of_var gs));
  assert_bool "typedef" (Name.var_contains_type ~typ:(TNamed ({tname = "lh"; ttype = list_head_t; treferenced = false}, [])) (Name.of_var gs));
  assert_bool "attribute" (Name.var_contains_type ~typ:(typeAddAttributes [Attr ("const", [])] list_head_t) (Name.of_var gs));
  assert_bool "absent" (not (Name.var_contains_type ~typ:s_t (Name.of_var c)))

let test_dummy _ =
  assert_bool "unknown" (Dummy.is_dummy (Dummy.unknown ()));
  assert_bool "threadret" (Dummy.is_dummy (Dummy.threadret ()));
  let f = makeGlobalVar "f" (TFun (voidPtrType, None, false, [])) in
  assert_bool "arg" (Dummy.is_dummy (Dummy.arg f));
  assert_bool "void variable" (not (Dummy.is_dummy ev));
  assert_bool "program variable" (not (Dummy.is_dummy gs))


(* The library tables of [Region]: every key is specified by some library of [LibraryFunctions] and occurs
   once in its table, and every argument position is below the number of arguments of the specification
   where that number is fixed (not for variable arguments). *)
let test_library_tables _ =
  let open Region.Library in
  let positions: 'a. 'a table -> ('a -> int list) -> (string * int list) list = fun t f -> List.map (fun (k, v) -> (k, f v)) t.entries in
  let none _ = [] in
  let tables = [
    "returns_arg", positions returns_arg (List.map source_position);
    "returns_library", positions returns_library none;
    "keeps_arg", positions keeps_arg (fun i -> [i]);
    "writes_arg_through", positions writes_arg_through Fun.id;
    "returns_copy", positions returns_copy none;
    "advances_dest", positions advances_dest none;
    "stores_through", positions stores_through (fun s -> 0 :: (match s.value with Val i | Ptr i -> i) :: Option.to_list s.back);
  ]
  in
  let libraries = ["c"; "posix"; "pthread"; "gcc"; "glibc"; "linux-userspace"; "linux-kernel"; "goblint"; "sv-comp";
                   "klever"; "ncurses"; "zstd"; "pcre"; "zlib"; "liblzma"; "legacy"] in
  let activated = GobConfig.get_list "lib.activated" in
  GobConfig.set_list "lib.activated" (List.map (fun l -> `String l) libraries);
  LibraryFunctions.reset_lazy ();
  Fun.protect ~finally:(fun () -> GobConfig.set_list "lib.activated" activated; LibraryFunctions.reset_lazy ()) (fun () ->
      List.iter (fun (table, entries) ->
          let keys = List.map fst entries in
          assert_equal ~msg:(table ^ ": duplicate key") (List.length keys) (List.length (List.sort_uniq String.compare keys));
          List.iter (fun (k, ps) ->
              let f = makeGlobalVar k (TFun (voidPtrType, None, true, [])) in
              assert_bool (table ^ ": " ^ k ^ " is not specified") (LibraryFunctions.is_specified f);
              let desc = LibraryFunctions.find f in
              let accepts n = match desc.accs (List.init n (fun _ -> zero)) with _ -> true | exception Invalid_argument _ -> false in
              match List.filter accepts (List.init 20 Fun.id) with
              | [n] -> List.iter (fun i -> assert_bool (Printf.sprintf "%s: %s has %d arguments, not %d" table k n (i + 1)) (i < n)) ps
              | _ -> ()
            ) entries
        ) tables
    )

let tests =
  "regionDomain" >::: [
    "canonical" >:: test_canonical;
    "overlap_join" >:: test_overlap_join;
    "set_join" >:: test_set_join;
    "partition" >:: test_partition;
    "unknown_no_connect" >:: test_unknown_no_connect;
    "merge_stages" >:: test_merge_stages;
    "closure_definition" >:: test_closure_definition;
    "link" >:: test_link;
    "private_top" >:: test_private_top;
    "classify" >:: test_classify;
    "confined" >:: test_confined;
    "index" >:: test_index;
    "deref" >:: test_deref;
    "deref_closure" >:: test_deref_closure;
    "cut_closed" >:: test_cut_closed;
    "contains" >:: test_contains;
    "dummy" >:: test_dummy;
    "library_tables" >:: test_library_tables;
  ]
