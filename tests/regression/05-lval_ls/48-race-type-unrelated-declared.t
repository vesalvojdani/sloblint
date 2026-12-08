Without ana.race.different-types, accesses through pointers to unknown targets at different types are assumed not to reach the same memory, and the assumption is declared once at each access that would race.

  $ goblint --enable warn.deterministic 48-race-type-unrelated-declared.c 2>&1 | grep -E "Race|Assumption"
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Access through pointer to unknown target is assumed not to reach the same memory as accesses at other types in race detection (enable ana.race.different-types to check it) (48-race-type-unrelated-declared.c:13:3-13:11)
  [Info][Assumption][Race] Access through pointer to unknown target is assumed not to reach the same memory as accesses at other types in race detection (enable ana.race.different-types to check it) (48-race-type-unrelated-declared.c:24:3-24:11)
  [Info][Assumption][Race] Accesses through pointers to unknown targets at different types are assumed not to reach the same memory in race detection (enable ana.race.different-types to check them)

With ana.race.different-types, they are checked against each other, and the race is reported at one of the two type-based memory locations, without the assumption.

  $ goblint --enable warn.deterministic --enable ana.race.different-types 48-race-type-unrelated-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location (struct S).g (race with conf. 100):
  [Info][Race] Memory locations race summary:
