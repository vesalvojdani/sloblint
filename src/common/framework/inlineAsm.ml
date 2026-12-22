(** Translation of inline assembly to CFG edges.

    An assembly statement becomes calls of internal library functions and assignments, which all analyses already handle:
    - The address of a memory operand is passed to [__goblint_asm_read], [__goblint_asm_write] or [__goblint_asm_atomic].
    - Any other input operand is read as an argument of [__goblint_asm_value] and any other output operand is assigned its unknown result.

    What an operand is used for follows from its constraint, except that the template is inspected (as x86 assembly in AT&T syntax) for two questions:
    - Is a memory operand accessed atomically? Only if all instructions with the operand are [lock]-prefixed or [xchg].
      An operand with a segment prefix but without [lock] (per-CPU data in Linux) is atomic only w.r.t. its own CPU, so not atomic here.
    - Is a memory input also written? This is allowed if there is a ["memory"] clobber and it is how Linux sets bits,
      so it is assumed if an instruction has the operand as its destination.

    Unsoundly assumed: the template accesses no other memory than its memory operands.
    This excludes memory that is reached via a pointer in a register or via a symbol and memory adjacent to an operand.
    A template that does so must have a ["memory"] clobber.
    In this case an [ASM] edge follows, whose transfer function declares the assumption.

    @see <https://gcc.gnu.org/onlinedocs/gcc/Extended-Asm.html> *)

open GoblintCil

let asm_function name = RichVarinfo.single ~name ~typ:(TFun (intType, Some [], true, []))
let asm_value = asm_function "__goblint_asm_value"
let asm_read = asm_function "__goblint_asm_read"
let asm_write = asm_function "__goblint_asm_write"
let asm_atomic = asm_function "__goblint_asm_atomic"

let label_regexp = Str.regexp "\\([ \t]*[A-Za-z0-9_.$]+:\\)*[ \t]*"
let lock_regexp = Str.regexp_case_fold "lock\\([ \t]+\\|$\\)"
let xchg_regexp = Str.regexp_case_fold "xchg[bwlq]?[ \t]"

(** Instructions that do not write their last operand, if it is in memory. *)
let read_only_regexp = Str.regexp_case_fold "\\(\\(bt\\|cmp\\|test\\|i?mul\\|i?div\\|push\\|call\\|jmp\\)[bwlq]?\\|ldmxcsr\\|clflush\\(opt\\)?\\|clwb\\|prefetch[a-z0-9]*\\)[ \t]"

let contains regexp s =
  match Str.search_forward regexp s 0 with
  | _ -> true
  | exception Not_found -> false

(** Last operand of an instruction, which is its destination. *)
let last_operand instruction =
  let rec last_operand depth i =
    if i < 0 then
      instruction
    else
      match instruction.[i] with
      | ')' -> last_operand (depth + 1) (i - 1)
      | '(' -> last_operand (depth - 1) (i - 1)
      | ',' when depth = 0 -> Str.string_after instruction (i + 1)
      | _ -> last_operand depth (i - 1)
  in
  last_operand 0 (String.length instruction - 1)

(** Instructions (and directives) of a template, each with whether it is atomic. *)
let instructions template =
  let rec instructions ~lock = function
    | [] -> []
    | line :: lines ->
      let skip regexp = if Str.string_match regexp line 0 then Str.match_end () else 0 in
      match skip label_regexp, skip lock_regexp with
      | 0, 0 when line = "" -> instructions ~lock lines
      | 0, 0 -> (lock || Str.string_match xchg_regexp line 0, line) :: instructions ~lock:false lines
      | 0, n -> instructions ~lock:true (Str.string_after line n :: lines) (* applies to next instruction, even after separator *)
      | n, _ -> instructions ~lock (Str.string_after line n :: lines)
  in
  String.concat "" template
  |> Str.global_replace (Str.regexp "%[%{|}]") "$" (* escaped % of register is not operand and escaped braces are not dialects *)
  |> Str.global_replace (Str.regexp "{\\([^{|}]*\\)|[^{}]*}") "\\1" (* first dialect is AT&T *)
  |> Str.global_replace (Str.regexp "/\\*\\([^*]\\|\\*+[^*/]\\)*\\*+/\\|#[^\n]*") " " (* comments *)
  |> Str.split (Str.regexp "[;\n]")
  |> instructions ~lock:false

(** Whether constraint only allows memory. *)
let is_memory constr =
  match Str.global_replace (Str.regexp "[=+&%]") "" constr with
  | "m" | "o" | "V" -> true
  | _ -> false

(** Whether address of lvalue depends on the state. *)
let is_state_dependent (host, offset) =
  let rec has_index = function
    | NoOffset -> false
    | Field (_, offset) -> has_index offset
    | Index (exp, offset) -> not (isConstant exp) || has_index offset
  in
  match host with
  | Var _ -> has_index offset
  | Mem _ -> true

let is_bitfield lval =
  match snd (removeOffsetLval lval) with
  | Field ({fbitfield = Some _; _}, NoOffset) -> true
  | _ -> false

(** Edges for an assembly statement with the given fields.
    Empty if it has no operands. *)
let edges ~template ~outputs ~inputs ~clobbers : Edge.t list =
  let instructions = instructions template in
  let is_tied i id constr = constr = string_of_int i || Option.fold ~none:false ~some:(fun id -> constr = "[" ^ id ^ "]") id in
  (* Occurrence of an operand in the template, by number or by name. *)
  let operand_regexp (i, id) =
    let name = match id with
      | Some id -> Printf.sprintf "\\(%d\\([^0-9]\\|$\\)\\|\\[%s\\]\\)" i (Str.quote id)
      | None -> Printf.sprintf "%d\\([^0-9]\\|$\\)" i
    in
    Str.regexp ("%[a-zA-Z]?" ^ name)
  in
  let is_atomic operands =
    let regexps = List.map operand_regexp operands in
    match List.filter (fun (_, instruction) -> List.exists (fun regexp -> contains regexp instruction) regexps) instructions with
    | [] -> false
    | instructions -> List.for_all fst instructions
  in
  let is_destination operand =
    let regexp = operand_regexp operand in
    List.exists (fun (_, instruction) ->
        not (Str.string_match read_only_regexp instruction 0)
        && contains regexp (if Str.string_match xchg_regexp instruction 0 then instruction else last_operand instruction)
      ) instructions
  in
  let (original_outputs, original_inputs) = (outputs, inputs) in
  let outputs = List.mapi (fun i (id, constr, lval) -> ((i, id), constr, lval)) outputs in
  let inputs = List.mapi (fun i (id, constr, exp) -> ((List.length outputs + i, id), constr, exp)) inputs in
  (* Whether an input is the old value of a memory output, as in ["=m" (x) : "m" (x)] and ["=m" (x) : "0" (x)]. *)
  let is_repeated ((i, id), constr, lval) (_, constr', exp) =
    is_memory constr && (is_memory constr' || is_tied i id constr') &&
    match exp with
    | Lval lval'
    | StartOf lval' -> CilType.Lval.equal lval lval'
    | _ -> false
  in
  let output ((operand, constr, lval) as output) =
    let repeated = List.filter (is_repeated output) inputs in
    let read = String.contains constr '+' || repeated <> [] in
    if not (is_memory constr) then
      (* Assigning one output could change the address of another, so addresses are passed together if they depend on the state. *)
      (if is_state_dependent lval && not (is_bitfield lval) then `Write (mkAddrOf lval) else `Assign lval) ::
      if read then [`Value (Lval lval)] else []
    else if is_atomic (operand :: List.map (fun (operand, _, _) -> operand) repeated) then
      [`Atomic (mkAddrOf lval)]
    else
      `Write (mkAddrOf lval) :: if read then [`Read (mkAddrOf lval)] else []
  in
  let input ((operand, constr, exp) as input) =
    match exp with
    | _ when List.exists (fun output -> is_repeated output input) outputs ->
      []
    | Lval lval
    | StartOf lval when is_memory constr ->
      if is_atomic [operand] then
        [`Atomic (mkAddrOf lval)]
      else
        `Read (mkAddrOf lval) :: if List.mem "memory" clobbers && is_destination operand then [`Write (mkAddrOf lval)] else []
    | _ ->
      [`Value exp]
  in
  let edges operands =
    let call ?lval f args = Edge.Proc (lval, Lval (var (f ())), args) in
    let call_all f = function
      | [] -> []
      | args -> [call f args]
    in
    (* Written memory also keeps its old value (may write), so the evaluation order of addresses does not matter. *)
    call_all asm_read (List.filter_map (function `Read addr -> Some addr | _ -> None) operands) @
    call_all asm_atomic (List.filter_map (function `Atomic addr -> Some addr | _ -> None) operands) @
    call_all asm_write (List.filter_map (function `Write addr -> Some addr | _ -> None) operands) @
    let values = List.filter_map (function `Value exp -> Some exp | _ -> None) operands in
    let (dependent, independent) = List.partition is_state_dependent (List.filter_map (function `Assign lval -> Some lval | _ -> None) operands) in
    match dependent @ independent with
    | [] -> call_all asm_value values
    | lval :: lvals -> call ~lval asm_value values :: List.map (fun lval -> call ~lval asm_value []) lvals
  in
  (* Empty template does not change its operands. In Linux this hides the origin of a value from the compiler, e.g. in RELOC_HIDE. *)
  let copied = match instructions, outputs with
    | [], [((i, id), constr, lval)] when isScalarType (Cilfacade.typeOfLval lval) ->
      let is_copied (_, constr', _) = is_tied i id constr' in
      if String.contains constr '+' then
        Some (lval, Lval lval, inputs)
      else (
        match List.partition is_copied inputs with
        | [(_, _, exp)], inputs ->
          let t = Cilfacade.typeOfLval lval in
          let exp =
            if isIntegralType t && isPointerType (Cilfacade.typeOf exp) then
              exp (* no cast to integer, because base would lose the address *)
            else
              Cilfacade.mkCast ~kind:Internal ~e:exp ~newt:t
          in
          Some (lval, exp, inputs)
        | _, _ -> None
      )
    | _, _ -> None
  in
  let operand_edges = match copied with
    | Some (lval, exp, inputs) -> edges (List.concat_map input inputs) @ [Assign (lval, exp)]
    | None -> edges (List.concat_map output outputs @ List.concat_map input inputs)
  in
  if operand_edges <> [] && instructions <> [] && List.mem "memory" clobbers then
    operand_edges @ [ASM (template, original_outputs, original_inputs)]
  else
    operand_edges
