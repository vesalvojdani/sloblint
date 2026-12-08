Without ana.race.direct-arithmetic, the access through the pointer to an unknown target is dropped and declared as an assumption.

  $ goblint --enable warn.deterministic 36-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location s.field (race with conf. 110): (36-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
  [Info][Assumption][Race] Access of arithmetic type int through pointer to unknown target is ignored in race detection (enable ana.race.direct-arithmetic to collect it) (36-race-arith-unknown-declared.c:14:3-14:15)
  [Info][Assumption][Race] Accesses of arithmetic type through pointers to unknown targets are ignored in race detection (enable ana.race.direct-arithmetic to collect them)

With ana.race.direct-arithmetic, the access is collected and its race is reported, without the assumption.

  $ goblint --enable warn.deterministic --enable ana.race.direct-arithmetic 36-race-arith-unknown-declared.c 2>&1 | grep -E "Race|Assumption"
  [Warning][Race] Memory location arr[?] (race with conf. 110): (36-race-arith-unknown-declared.c:8:5-8:11)
  [Warning][Race] Memory location s.field (race with conf. 110): (36-race-arith-unknown-declared.c:9:10-9:11)
  [Info][Race] Memory locations race summary:
