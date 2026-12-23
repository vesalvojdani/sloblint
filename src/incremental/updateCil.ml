(** Combination of CIL files using comparison results. *)

open GoblintCil
open CompareCIL
open MaxIdUtil
open MyCFG

include UpdateCil0

(** Hash tables with varinfo records as keys. Unlike in [Cilfacade.VarinfoH], keys are not identified by their ids, which {!update_ids} changes. *)
module VarinfoRecordH = Hashtbl.Make (struct
    type t = varinfo
    let equal = (==)
    let hash v = Hashtbl.hash v.vname
  end)

(** Visitor that replaces every occurrence of a varinfo by the one that [vars] maps it to.
    For the definition of a variable, the initializer is moved to the new varinfo, because CIL requires that both share it. *)
class replace_vars_visitor (vars: varinfo VarinfoRecordH.t) = object
  inherit nopCilVisitor

  method! vglob = function
    | GVar (v, init, loc) ->
      begin match VarinfoRecordH.find_opt vars v with
        | Some old_v ->
          old_v.vinit.init <- init.init;
          ChangeDoChildrenPost ([GVar (old_v, old_v.vinit, loc)], Fun.id)
        | None -> DoChildren
      end
    | _ -> DoChildren

  method! vvdec v =
    match VarinfoRecordH.find_opt vars v with
    | Some old_v -> ChangeDoChildrenPost (old_v, Fun.id)
    | None -> DoChildren

  method! vvrbl v =
    match VarinfoRecordH.find_opt vars v with
    | Some old_v -> ChangeTo old_v
    | None -> SkipChildren
end

(** Gives the globals, locals and statements of [new_file] the ids that they have in [old_file], or new ids if they are added or changed.
    A global that keeps its id is afterwards represented in [new_file] by its varinfo from [old_file], with the other fields updated. *)
let update_ids (old_file: file) (ids: max_ids) (new_file: file) (changes: change_info) =
  UpdateCil0.init (); (* reset for server mode *)

  let vid_max = ref ids.max_vid in
  let sid_max = ref ids.max_sid in

  let update_vid_max vid = update_id_max vid_max vid in
  let update_sid_max sid = update_id_max sid_max sid  in

  let make_vid () =
    incr vid_max;
    !vid_max
  in
  let make_sid () =
    incr sid_max;
    !sid_max
  in
  (* Maps the varinfos of the globals in the new file that keep their id to their varinfos from the old file. *)
  let kept_vars = VarinfoRecordH.create 113 in
  (* Gives the global [v] of the new file the id of [old_v], and lets [old_v] replace [v] in the new file.
     Unchanged functions get their old bodies, which contain [old_v]. If the new file also contained [v], a renaming in the next version would only reach one of the two. [CompareCIL] goes by names and would then find the global under its old name in these bodies. Such a function would get a new id, although its unchanged callers call the old one, and races and values would be missed. *)
  let keep_var (v: varinfo) (old_v: varinfo) =
    v.vid <- old_v.vid;
    update_vid_max v.vid;
    old_v.vname <- v.vname;
    old_v.vtype <- v.vtype;
    old_v.vattr <- v.vattr;
    old_v.vstorage <- v.vstorage;
    old_v.vinline <- v.vinline;
    old_v.vdecl <- v.vdecl;
    old_v.vaddrof <- v.vaddrof;
    old_v.vreferenced <- v.vreferenced;
    VarinfoRecordH.replace kept_vars v old_v
  in
  let override_fundec (target: fundec) (src: fundec) =
    target.sbody <- src.sbody;
    target.sallstmts <- src.sallstmts;
    target.sformals <- src.sformals;
    target.slocals <- src.slocals;
    target.smaxid <- src.smaxid;
    target.smaxstmtid <- src.smaxstmtid;
    target.svar <- src.svar;
  in
  let reset_fun (f: fundec) (old_f: fundec) =
    keep_var f.svar old_f.svar;
    List.iter2 (fun l o_l -> l.vid <- o_l.vid; o_l.vname <- l.vname) f.slocals old_f.slocals;
    List.iter2 (fun lo o_f -> lo.vid <- o_f.vid; o_f.vname <- lo.vname) f.sformals old_f.sformals;
    List.iter2 (fun s o_s -> s.sid <- o_s.sid) f.sallstmts old_f.sallstmts;
    List.iter (fun s -> store_node_location (Statement s) (Cilfacade.get_stmtLoc s)) f.sallstmts;

    store_node_location (Function f) f.svar.vdecl;
    store_node_location (FunctionEntry f) f.svar.vdecl;
    override_fundec f old_f;
    List.iter (fun l -> update_vid_max l.vid) f.slocals;
    List.iter (fun f -> update_vid_max f.vid) f.sformals;
    List.iter (fun s -> update_sid_max s.sid) f.sallstmts;
  in
  let reset_globals (glob: unchanged_global) =
    try
      match glob.current.def, glob.old.def with
      | Some (Fun nw), Some (Fun old) -> reset_fun nw old
      | Some (Var nw), Some (Var old) -> keep_var nw old
      | _, _ -> match glob.current.decls, glob.old.decls with
        | Some nw, Some old -> keep_var nw old
        | _, _ -> ()
    with Failure m -> ()
  in
  let assign_same_id fallstmts (old_n, n) = match old_n, n with
    | Statement old_s, Statement s -> if List.exists (fun s' -> Node.equal n (Statement s')) fallstmts then (s.sid <- old_s.sid; update_sid_max s.sid)
    | FunctionEntry old_f, FunctionEntry f -> f.svar.vid <- old_f.svar.vid; update_vid_max f.svar.vid
    | Function old_f, Function f -> f.svar.vid <- old_f.svar.vid; update_vid_max f.svar.vid
    | _ -> raise (Failure "Node tuple falsely classified as unchanged nodes")
  in
  let reset_changed_stmt (unchangedNodes: node list) s =
    if not (List.exists (fun n -> Node.equal n (Statement s)) unchangedNodes) then s.sid <- make_sid ()
  in
  let reset_changed_fun (f: fundec) (old_f: fundec) unchangedHeader (diff: nodes_diff option) =
    keep_var f.svar old_f.svar;
    if unchangedHeader then
      List.iter2 (fun f old_f -> f.vid <- old_f.vid; update_vid_max f.vid) f.sformals old_f.sformals
    else List.iter (fun f -> f.vid <- make_vid ()) f.sformals;
    (* diff is None if the function header changed or locals and the cfg was not compared. In this case, proceed as before
       and renew all ids of the function. Otherwise the function header and locals are unchanged and the cfg was compared.
       Then we can reset all ids of f's varinfo, its locals, formals and unchanged nodes and renew all ids of the remaining nodes*)
    match diff with
    | None -> List.iter (fun l -> l.vid <- make_vid ()) f.slocals;
      List.iter (fun s -> s.sid <- make_sid ()) f.sallstmts;
    | Some d -> List.iter2 (fun l o_l -> l.vid <- o_l.vid) f.slocals old_f.slocals;
      List.iter (fun l -> update_vid_max l.vid) f.slocals;
      (* Keeping this order when updating ids is very important since Node.equal in assign_same_id tests only
         for id equality. Otherwise some new nodes might not receive a new id and lead to duplicate ids in the
         respective function *)
      List.iter (reset_changed_stmt (List.map snd d.unchangedNodes)) f.sallstmts;
      List.iter (assign_same_id f.sallstmts) d.unchangedNodes
  in
  let update_var (v: varinfo) =
    v.vid <- make_vid ()
  in
  let reset_changed_globals (changed: changed_global) =
    match (changed.current.def, changed.old.def) with
    | Some (Fun nw), Some (Fun old) -> reset_changed_fun nw old changed.unchangedHeader changed.diff
    | Some (Var nw), Some (Var old) -> update_var nw
    | None, None -> (match (changed.current.decls, changed.old.decls) with
        | Some nw, Some old -> update_var nw
        | _ -> ())
    | _ -> ()
  in
  let update_fun (f: fundec) =
    f.svar.vid <- make_vid ();
    List.iter (fun l -> l.vid <- make_vid ()) f.slocals;
    List.iter (fun f -> f.vid <- make_vid ()) f.sformals;
    List.iter (fun s -> s.sid <- make_sid ()) f.sallstmts;
  in
  let update_globals (glob: global_col) =
    try
      match glob.def with
      | Some (Fun nw) -> update_fun nw
      | Some (Var nw) -> update_var nw
      | _ -> match glob.decls with
        | Some v1 -> update_var v1
        | _ -> ()
    with Failure m -> ()
  in
  List.iter reset_globals changes.unchanged;
  List.iter reset_changed_globals changes.changed;
  List.iter update_globals changes.added;
  visitCilFile (new replace_vars_visitor kept_vars) new_file;

  (* Update the sid_max and vid_max *)
  Cil.iterGlobals new_file (update_max_ids ~sid_max ~vid_max);
  (* increment the sid so that the *unreachable* nodes that are introduced afterwards get unique sids *)
  while !sid_max > Cil.new_sid () do
    ()
  done;
  {max_sid = !sid_max; max_vid = !vid_max}
