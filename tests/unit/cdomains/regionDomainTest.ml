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
let glob part = (part, false, G.Funs.empty ())

let test_partition _ =
  let pa = Part.add (ns [gf; Name.of_var h]) (Part.add (ns [gh; Name.of_var gs]) (Part.empty ())) in
  assert_equal ~printer:string_of_int 2 (Part.cardinal pa);
  eq_names (ns [Name.of_var g; Name.of_var h; Name.of_var gs]) (G.closure (glob pa) (ns [Name.of_var g]));
  eq_names (nsb [gf; Name.of_var h]) (G.closure (glob pa) (nsb [gf]));
  eq_names (ns [Name.of_var c]) (G.closure (glob pa) (ns [Name.of_var c]));
  let pb = Part.add (ns [Name.of_var g]) pa in
  assert_equal ~printer:string_of_int 1 (Part.cardinal pb);
  assert_bool "leq" (Part.leq pa pb && not (Part.leq pb pa));
  (* closures are cached per partition: a changed partition gives its own answer, and back again *)
  eq_names (nsb [Name.of_var g; Name.of_var h; Name.of_var gs]) (G.closure (glob pb) (nsb [gf]));
  eq_names (nsb [gf; Name.of_var h]) (G.closure (glob pa) (nsb [gf]));
  eq_names (ns [Name.of_var c]) (G.closure (glob pb) (ns [Name.of_var c]));
  assert_bool "join" (Part.equal pb (Part.join pa (Part.add (ns [Name.of_var g]) (Part.empty ()))))

let d0 = D.set q (nsb [Name.of_var l]) (D.set p (Names.fresh ()) (D.entry ()))

let test_link _ =
  let g0 = G.bot () in
  let check_nothing s =
    let (gc, d) = link g0 d0 s in
    assert_bool "no contribution" (G.is_bot gc); assert_bool "same state" (D.equal d d0) in
  check_nothing (Names.empty ());
  check_nothing (Names.fresh ());
  check_nothing (ns [c_slot (Lval (var i))]);
  (* bullet promotion *)
  let (gc, d) = link g0 d0 (nsb [Name.of_var h]) in
  eq_names (ns [Name.of_var h]) (D.find p d);
  eq_names (ns [Name.of_var l; Name.of_var h]) (D.find q d);
  eq_names (ns [Name.of_var h]) (D.fresh_in d);
  assert_bool "class" (Part.equal (Part.add (ns [Name.of_var h]) (Part.empty ())) (G.part gc));
  (* bullet with one symbolic name: promoted, not added *)
  let (gc, d) = link g0 d0 (nsb [c_slot (Lval (var i))]) in
  eq_names (ns [c_slot (Lval (var i))]) (D.find p d);
  assert_bool "not added" (G.is_bot gc);
  (* two indexed names of one array collapse to the family *)
  let (gc, _) = link g0 d0 (ns [c_slot (Lval (var i)); c_slot (Lval (var j))]) in
  assert_bool "family" (Part.equal (Part.add (ns [c_slot_family]) (Part.empty ())) (G.part gc));
  (* indexed name with another name: cut before the first index *)
  let (gc, _) = link g0 d0 (ns [c_slot (Lval (var i)); Name.of_var h]) in
  assert_bool "cut" (Part.equal (Part.add (ns [c_slot_family; Name.of_var h]) (Part.empty ())) (G.part gc));
  (* #unknown *)
  let (gc, d) = link g0 d0 (nsb [unknown ()]) in
  eq_names (ns [unknown ()]) (D.find p d);
  assert_bool "top" (is_top gc (D.find p d));
  assert_bool "top via class" (is_top (G.join gc (G.of_class (ns [unknown (); Name.of_var h]))) (ns [Name.of_var h]))

let test_private_top _ =
  let g0 = G.bot () in
  assert_bool "private" (is_private g0 (nsb [Name.of_var l]));
  let g1 = G.of_class (ns [Name.of_var l; Name.of_var h]) in
  assert_bool "not private" (not (is_private g1 (ns [Name.of_var l])));
  let gh = G.join g0 (G.set_havoc ()) in
  assert_bool "havoc top" (is_top gh (ns [Name.of_var h]));
  assert_bool "havoc fresh" (not (is_top gh (Names.fresh ())));
  assert_bool "havoc private" (not (is_top gh (ns [Name.of_var l])));
  assert_bool "no havoc" (not (is_top g0 (ns [Name.of_var h])))

let test_classify _ =
  let g0 = G.bot () in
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
  (* no prefix of the type: kept under assumption W *)
  eq_name ci (Name.deref ~typ:s_t ci);
  eq_name (unknown ()) (Name.deref ~typ:s_t (unknown ()))

let test_deref_closure _ =
  (* gw = &d.w links {gw, d.w}; a pointer loaded from gw and cast to struct dev * reaches d *)
  let d_w = (d_var, `Field (fld dev_ci "w", `NoOffset)) in
  let gc = G.of_class (ns [Name.of_var gw; d_w]) in
  let r = deref gc ~typ:dev_t (ns [Name.of_var gw]) in
  assert_bool "covers d" (Names.leq (ns [Name.of_var d_var]) r);
  assert_bool "overlaps d.buf" (Names.overlaps (G.closure gc r) (ns [(d_var, `Field (fld dev_ci "buf", `NoOffset))]));
  (* at the member's own type nothing is cut *)
  eq_names (ns [Name.of_var gw]) (deref gc ~typ:list_head_t (ns [Name.of_var gw]));
  eq_names (ns [Name.of_var gw]) (deref (G.bot ()) ~typ:dev_t (ns [Name.of_var gw]))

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

let tests =
  "regionDomain" >::: [
    "canonical" >:: test_canonical;
    "overlap_join" >:: test_overlap_join;
    "set_join" >:: test_set_join;
    "partition" >:: test_partition;
    "link" >:: test_link;
    "private_top" >:: test_private_top;
    "classify" >:: test_classify;
    "index" >:: test_index;
    "deref" >:: test_deref;
    "deref_closure" >:: test_deref_closure;
    "contains" >:: test_contains;
    "dummy" >:: test_dummy;
  ]
