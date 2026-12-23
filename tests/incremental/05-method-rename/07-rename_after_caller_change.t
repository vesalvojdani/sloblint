Run Goblint on the initial program version

  $ analyze () { goblint --conf 07-rename_after_caller_change.json --enable incremental.save "$@" 07-rename_after_caller_change.c 2>&1 | grep -E 'change_info|Memory location |uncalled:' | sed -r 's/change_info = \{ unchanged = [[:digit:]]+; (.*) \}$/\1/'; }
  $ analyze

Change the caller of foo, such that it gets a new body

  $ chmod +w 07-rename_after_caller_change.c
  $ patch -b <07-rename_after_caller_change.patch
  patching file 07-rename_after_caller_change.c
  $ analyze --enable incremental.load
  [Info] changed = 1 (with unchangedHeader = 1); added = 0; removed = 0

Rename foo to bar

  $ patch -b <07-rename_after_caller_change_2.patch
  patching file 07-rename_after_caller_change.c
  $ analyze --enable incremental.load
  [Info] changed = 0 (with unchangedHeader = 0); added = 0; removed = 0

Call a new function foo instead: bar must not be taken for it, and the race in it must be found

  $ patch -b <07-rename_after_caller_change_3.patch
  patching file 07-rename_after_caller_change.c
  $ analyze --enable incremental.load
  [Info] changed = 1 (with unchangedHeader = 1); added = 1; removed = 0
  [Warning][Deadcode] Function 'bar' is uncalled: 1 LLoC (07-rename_after_caller_change.c:5:1-6:1)
  [Warning][Race] Memory location glob (race with conf. 110): (07-rename_after_caller_change.c:3:5-3:9)
