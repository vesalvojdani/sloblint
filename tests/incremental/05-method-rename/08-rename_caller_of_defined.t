Run Goblint on the initial program version

  $ analyze () { goblint --conf 08-rename_caller_of_defined.json --enable incremental.save "$@" 08-rename_caller_of_defined.c 2>&1 | grep -E 'change_info|Memory location |dead:' | sed -r 's/change_info = \{ unchanged = [[:digit:]]+; (.*) \}$/\1/'; }
  $ analyze
    dead: 0
  [Warning][Race] Memory location g (race with conf. 110): (08-rename_caller_of_defined.c:3:5-3:6)

Rename foo, and add a body to the function that it calls, such that foo counts as changed

  $ chmod +w 08-rename_caller_of_defined.c
  $ patch -b <08-rename_caller_of_defined.patch
  patching file 08-rename_caller_of_defined.c
  $ analyze --enable incremental.load
  [Info] changed = 1 (with unchangedHeader = 1); added = 1; removed = 1
    dead: 0
  [Warning][Race] Memory location g (race with conf. 110): (08-rename_caller_of_defined.c:3:5-3:6)

Change a comment: the unchanged caller of foo must still call the function under its new name, so the race must be found

  $ patch -b <08-rename_caller_of_defined_2.patch
  patching file 08-rename_caller_of_defined.c
  $ analyze --enable incremental.load
  [Info] changed = 0 (with unchangedHeader = 0); added = 0; removed = 0
    dead: 0
  [Warning][Race] Memory location g (race with conf. 110): (08-rename_caller_of_defined.c:3:5-3:6)
