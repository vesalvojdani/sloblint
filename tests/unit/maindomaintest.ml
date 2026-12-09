open Goblint_lib
(* open! Defaults (* Enums / ... need initialized conf *) *)
open GoblintCil

module PrintableChar =
struct
  include Printable.StdLeaf
  type t = char [@@deriving eq, ord, hash, to_yojson]
  let name () = "char"
  let show x = String.make 1 x

  module P =
  struct
    type nonrec t = t
    let show = show
  end
  include Printable.SimpleShow (P)

  let elems = ['a'; 'b'; 'c'; 'd']
end

module ArbitraryLattice = SetDomain.FiniteSet (PrintableChar)

module HoareArbitrary = HoareDomain.Set_LiftTop (ArbitraryLattice) (struct let topname = "Top" end)
module HoareArbitrary_NoTop = HoareDomain.Set (ArbitraryLattice)


(* [RegionDomain.Names] and [RegionDomain.Part] over the names of two variables: the arbitrary sets are
   built with their own normalizing [add]. *)
module RegionNames =
struct
  include RegionDomain.Names
  let ci = Cil.mkCompInfo true "region_s" (fun _ -> [("f", Cil.intType, None, [], Cil.locUnknown); ("g", Cil.intType, None, [], Cil.locUnknown)]) []
  let x = Cil.makeGlobalVar "region_x" (Cil.TComp (ci, []))
  let y = Cil.makeGlobalVar "region_y" (Cil.TComp (ci, []))
  let elts: RegionDomain.Elt.t list =
    RegionDomain.Names.bullet :: List.concat_map (fun v ->
        [`Left (v, `NoOffset); `Left (v, `Field (Cil.getCompField ci "f", `NoOffset)); `Left (v, `Field (Cil.getCompField ci "g", `NoOffset))]
      ) [x; y]
  let arbitrary () = QCheck.map ~rev:elements of_list (QCheck.list_size (QCheck.Gen.int_bound 3) (QCheck.make ~print:RegionDomain.Elt.show (QCheck.Gen.oneof_list elts)))
end
module RegionPart =
struct
  include RegionDomain.Part
  let arbitrary () =
    QCheck.map ~rev:elements (List.fold_left (fun p c -> add c p) (empty ()))
      (QCheck.list_size (QCheck.Gen.int_bound 3) (RegionNames.arbitrary ()))
end

let domains: (module Lattice.S) list = [
  (* (module IntDomainProperties.IntegerSet); (* TODO: top properties error *) *)
  (module IntDomain.Lifted); (* not abstraction of IntegerSet *)

  (* TODO: fix *)
  (* (module IntDomain.Enums); *)
  (* (module IntDomain.IntDomTuple); *)

  (module ArbitraryLattice);
  (module HoareArbitrary);
  (module HoareArbitrary_NoTop);
  (module HoareDomain.MapBot[@alert "-deprecated"] (ArbitraryLattice) (HoareArbitrary));
  (module HoareDomain.MapBot[@alert "-deprecated"] (ArbitraryLattice) (HoareArbitrary_NoTop));
  (module RegionNames);
  (module RegionPart);
]

let nonAssocDomains: (module Lattice.S) list = []

let intDomains: (module IntDomainProperties.S2) list = [
  (module IntDomain.SOverflowUnlifter(IntDomain.Interval));
  (module IntDomainProperties.MakeS2 (IntDomain.Enums));
  (module IntDomainProperties.MakeS2 (IntDomain.Congruence));
  (module IntDomain.SOverflowUnlifter(IntDomain.IntervalSet));
  (module IntDomain.SOverflowUnlifter(IntDomain.Bitfield));
  (* (module IntDomain.Flattened); *)
  (* (module IntDomain.Booleans); *)
  (* (module IntDomain.IntDomTuple); *)
]

let nonAssocIntDomains: (module IntDomainProperties.S2) list = [
  (module IntDomainProperties.MakeS2 (IntDomain.DefExc));
]

(* TODO: make arbitrary ikind part of domain test for better efficiency *)
let ikinds: Cil.ikind list = [
  IChar;
  ISChar;
  IUChar;
  (* IBool; *) (* see https://github.com/goblint/analyzer/pull/1111 *)
  IInt;
  IUInt;
  IShort;
  IUShort;
  ILong;
  IULong;
  ILongLong;
  IULongLong;
]

let testsuite =
  domains
  |> List.concat_map (fun d ->
      let module D = (val d: Lattice.S) in
      let module DP = DomainProperties.All (D) in
      DP.tests
    )
let nonAssocTestsuite =
  nonAssocDomains
  |> List.concat_map (fun d ->
      let module D = (val d: Lattice.S) in
      let module DP = DomainProperties.AllNonAssoc (D) in
      DP.tests
    )

let old_intdomains intDomains =
  GobList.cartesian_map (fun d ik ->
      let module D = (val d: IntDomainProperties.S2) in
      let module Ikind = struct let ikind () = ik end in
      (module IntDomainProperties.WithIkind (D) (Ikind): IntDomainProperties.OldSWithIkind)
    ) intDomains ikinds
let intTestsuite =
  old_intdomains intDomains
  |> List.concat_map (fun d ->
      let module D = (val d: IntDomainProperties.OldSWithIkind) in
      let module DP = IntDomainProperties.All (D) in
      DP.tests
    )
let nonAssocIntTestsuite =
  old_intdomains nonAssocIntDomains
  |> List.concat_map (fun d ->
      let module D = (val d: IntDomainProperties.OldSWithIkind) in
      let module DP = IntDomainProperties.AllNonAssoc (D) in
      DP.tests
    )

let all_testsuite = testsuite @ nonAssocTestsuite @ intTestsuite @ nonAssocIntTestsuite
