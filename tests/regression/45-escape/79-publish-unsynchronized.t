Storing the address of x is not synchronized with reading it, so an assumption is declared.
That of y is synchronized by a mutex, and that of z by creating the thread.
  $ goblint 79-publish-unsynchronized.c 2>&1 | grep "Assert\|Assumption"
  [Success][Assert] Assertion "r == 1" will succeed (79-publish-unsynchronized.c:13:5-13:28)
  [Success][Assert] Assertion "*h == 1" will succeed (79-publish-unsynchronized.c:17:5-17:29)
  [Info][Assumption] Threads that read the address of x without synchronization are assumed to see earlier writes to it (79-publish-unsynchronized.c:29:3-29:9)
  [Info][Assumption] Threads that read the address of x without synchronization are assumed to see earlier writes to it
