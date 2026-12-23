The solver does not reach a fixpoint for the initial program version, so the check is wrongly said to succeed

  $ goblint --conf 21-unverified.json --enable incremental.save 21-unverified.c 2>&1 | grep -E 'Assert|Fixpoint not reached$'
  [Success][Assert] Assertion "prev <= 2" will succeed (21-unverified.c:18:5-18:31)
  [Error][Unsound] Fixpoint not reached

Apply patch, which does not change the functions with the unreached fixpoint

  $ chmod +w 21-unverified.c
  $ patch -b <21-unverified.patch
  patching file 21-unverified.c

The incremental run must not reuse the wrong result without the error

  $ goblint --conf 21-unverified.json --enable incremental.load 21-unverified.c 2>&1 | grep -E 'Assert|Fixpoint not reached$'
  [Warning][Assert] Assertion "prev <= 2" is unknown. (21-unverified.c:18:5-18:31)
