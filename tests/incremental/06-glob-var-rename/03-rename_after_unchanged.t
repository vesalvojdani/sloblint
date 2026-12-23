Run Goblint on the initial program version

  $ analyze () { goblint --conf 03-rename_after_unchanged.json --enable incremental.save "$@" 03-rename_after_unchanged.c 2>&1 | grep -E 'change_info|Memory location |dead:' | sed -r 's/change_info = \{ unchanged = [[:digit:]]+; (.*) \}$/\1/'; }
  $ analyze
    dead: 0
  [Warning][Race] Memory location foo (race with conf. 110): (03-rename_after_unchanged.c:3:5-3:8)

Change a comment, such that every function is unchanged and gets its old body

  $ chmod +w 03-rename_after_unchanged.c
  $ patch -b <03-rename_after_unchanged.patch
  patching file 03-rename_after_unchanged.c
  $ analyze --enable incremental.load
  [Info] changed = 0 (with unchangedHeader = 0); added = 0; removed = 0
    dead: 0
  [Warning][Race] Memory location foo (race with conf. 110): (03-rename_after_unchanged.c:4:5-4:8)

Rename the global

  $ patch -b <03-rename_after_unchanged_2.patch
  patching file 03-rename_after_unchanged.c
  $ analyze --enable incremental.load
  [Info] changed = 0 (with unchangedHeader = 0); added = 0; removed = 0
    dead: 0
  [Warning][Race] Memory location bar (race with conf. 110): (03-rename_after_unchanged.c:4:5-4:8)

Change a comment again: set must not be taken for a new function, and the race must still be found

  $ patch -b <03-rename_after_unchanged_3.patch
  patching file 03-rename_after_unchanged.c
  $ analyze --enable incremental.load
  [Info] changed = 0 (with unchangedHeader = 0); added = 0; removed = 0
    dead: 0
  [Warning][Race] Memory location bar (race with conf. 110): (03-rename_after_unchanged.c:5:5-5:8)
