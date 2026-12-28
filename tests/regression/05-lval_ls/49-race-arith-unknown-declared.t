Without ana.race.direct-arithmetic, the access through the pointer to an unknown target is dropped and declared as an assumption.

  $ goblint --enable warn.deterministic 49-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location s.field (race with conf. 110): (49-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Accesses of arithmetic types through pointers with unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to check them) (49-race-arith-unknown-declared.c:14:3-14:15)
  [Info][Assumption][Race] Accesses of arithmetic types through pointers with unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to check them)

With ana.race.direct-arithmetic, the access is collected and its race is reported, without the assumption.

  $ goblint --enable warn.deterministic --enable ana.race.direct-arithmetic 49-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location arr[?] (race with conf. 110): (49-race-arith-unknown-declared.c:8:5-8:11)
  [Warning][Race] Memory location s.field (race with conf. 110): (49-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
