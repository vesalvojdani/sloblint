  $ goblint --set ana.activated[+] memOutOfBounds --enable ana.int.interval 45-oob-speculate-overflow.c
  [Warning] The memOutOfBounds analysis enables cil.addNestedScopeAttr.
  [Info][Assumption] Heap allocation is assumed not to fail (45-oob-speculate-overflow.c:10:3-10:37)
  [Warning][Behavior > Undefined > NullPointerDereference][CWE-476] May dereference NULL pointer (45-oob-speculate-overflow.c:15:7-15:23)
  [Info][Assumption] Write through an unknown pointer is assumed to change no variable or heap memory of the program (45-oob-speculate-overflow.c:15:7-15:23)
  [Warning][Unknown] Size of lval dereference expression *(buffer + i) + j is top. Out-of-bounds memory access may occur (45-oob-speculate-overflow.c:15:7-15:23)
  [Warning][Behavior > Undefined > MemoryOutOfBoundsAccess][CWE-823] Size of pointer *(buffer + i) + j is top. Memory out-of-bounds access might occur due to pointer arithmetic (45-oob-speculate-overflow.c:15:7-15:23)
  [Info][Assumption] Heap allocation is assumed not to fail (45-oob-speculate-overflow.c:21:8-21:23)
  [Warning][Behavior > Undefined > MemoryOutOfBoundsAccess][CWE-823] Could not compare size of dest (42) with address offset (1) count (⊤) in function memset. Memory out-of-bounds access may occur (45-oob-speculate-overflow.c:23:3-23:22)
  [Info][Assumption] Elements of local arrays are assumed to be written before they are read (45-oob-speculate-overflow.c:26:1-35:1)
  [Warning][Unknown] size of error: Array is so long that its size can't be represented with an OCaml int. (45-oob-speculate-overflow.c:32:13-32:25)
  [Error][Behavior > Undefined > MemoryOutOfBoundsAccess][CWE-823] Size of pointer is 18446744073709551608 (in bytes). It is offset by -8 (in bytes) due to pointer arithmetic. Memory out-of-bounds access must occur (45-oob-speculate-overflow.c:34:3-34:19)
  [Info][Deadcode] Logical lines of code (LLoC) summary:
    live: 24
    dead: 0
    total lines: 24
  [Info][Assumption] Elements of local arrays are assumed to be written before they are read
  [Info][Assumption] Heap allocation is assumed not to fail
  [Info][Assumption] Write through an unknown pointer is assumed to change no variable or heap memory of the program
