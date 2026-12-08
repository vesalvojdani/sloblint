Without ana.race.different-types, an access through a char pointer of unknown target is assumed not to reach a variable of another type, and the assumption is declared once at each access that would race.

  $ goblint --enable warn.deterministic --enable ana.race.direct-arithmetic 57-race-type-char-declared-assumed.c 2>&1 | grep -E "Race|Assumption"
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Access through pointer to unknown target is assumed not to reach the same memory as accesses at other types in race detection (enable ana.race.different-types to check it) (57-race-type-char-declared-assumed.c:10:3-10:9)
  [Info][Assumption][Race] Access through pointer to unknown target is assumed not to reach the same memory as accesses at other types in race detection (enable ana.race.different-types to check it) (57-race-type-char-declared-assumed.c:17:3-17:11)
  [Info][Assumption][Race] Accesses through pointers to unknown targets at different types are assumed not to reach the same memory in race detection (enable ana.race.different-types to check them)

With ana.race.different-types, they are checked against each other, and the race is reported at the variable, without the assumption.

  $ goblint --enable warn.deterministic --enable ana.race.direct-arithmetic --enable ana.race.different-types 57-race-type-char-declared-assumed.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location gt.k (race with conf. 110): (57-race-type-char-declared-assumed.c:6:10-6:12)
  [Info][Race] Memory locations race summary:
