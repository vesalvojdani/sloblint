An access through a pointer to a block-scoped local declares an assumption, also if the pointer may have an unknown target (i).
  $ goblint --set ana.activated[+] useAfterFree 96-uaf-block-scope-ended.c 2>&1 | grep Assumption
  [Info][Assumption] Access through a pointer to block-scoped local x is assumed to be within the lifetime of its block (96-uaf-block-scope-ended.c:20:3-20:21)
  [Info][Assumption] Access through a pointer to block-scoped local i is assumed to be within the lifetime of its block (96-uaf-block-scope-ended.c:25:3-25:21)
  [Info][Assumption] Access through a pointer to block-scoped local i is assumed to be within the lifetime of its block
  [Info][Assumption] Access through a pointer to block-scoped local x is assumed to be within the lifetime of its block
