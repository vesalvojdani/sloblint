Without ana.race.direct-arithmetic, the access through the pointer to an unknown target is dropped and declared as an assumption.

  $ goblint --enable warn.deterministic 49-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location s.field (race with conf. 110): (49-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Accesses of arithmetic types through pointers with unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to check them) (49-race-arith-unknown-declared.c:14:3-14:15)
  [Info][Assumption][Race] Accesses through pointers with unknown targets are assumed not to reach memory that is accessed at another type (enable ana.race.different-types to check them) (49-race-arith-unknown-declared.c:24:3-24:13)
  [Info][Assumption][Race] Accesses of arithmetic types through pointers with unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to check them)
  [Info][Assumption][Race] Accesses through pointers with unknown targets are assumed not to reach memory that is accessed at another type (enable ana.race.different-types to check them)

With ana.race.direct-arithmetic, the access is collected and its race is reported, without the first assumption. The second one is about `q->field`, which might reach `arr`.

  $ goblint --enable warn.deterministic --enable ana.race.direct-arithmetic 49-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location arr[?] (race with conf. 110): (49-race-arith-unknown-declared.c:8:5-8:11)
  [Warning][Race] Memory location s.field (race with conf. 110): (49-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Accesses through pointers with unknown targets are assumed not to reach memory that is accessed at another type (enable ana.race.different-types to check them) (49-race-arith-unknown-declared.c:24:3-24:13)
  [Info][Assumption][Race] Accesses through pointers with unknown targets are assumed not to reach memory that is accessed at another type (enable ana.race.different-types to check them)
