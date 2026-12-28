# Assumptions

Goblint makes the following (implicit) assumptions about the systems and programs it analyzes.

_NB! This list is likely incomplete._

1. `PTHREAD_MUTEX_DEFAULT` is a non-recursive mutex type.

    Although the [POSIX Programmer's Manual](https://linux.die.net/man/3/pthread_mutexattr_settype) states that

    > An implementation may map this mutex to one of the other mutex types.

    including `PTHREAD_MUTEX_RECURSIVE`, on Linux and OSX it seems to be mapped to `PTHREAD_MUTEX_NORMAL`.
    Goblint assumes this to be the case.

    This affects the `maylocks` analysis.

    See [PR #1414](https://github.com/goblint/analyzer/pull/1414).

2.  Pointer arithmetic does not overflow.

    [C11's N1570][n1570] at 6.5.6.8 states that

    > When an expression that has integer type is added to or subtracted from a pointer, the result has the type of the pointer operand.
    > [...]
    > the evaluation shall not produce an overflow; otherwise, the behavior is undefined.

    after a long list of defined behaviors.

    Goblint does not report overflow and out-of-bounds pointer arithmetic (when the pointer _is not dereferenced_).
    This affects the overflow analysis (SV-COMP no-overflow property) in the `base` analysis.

    This _does not_ affect the `memOutOfBounds` analysis (SV-COMP valid-memsafety property), which is for undefined behavior from _dereferencing_ such out-of-bounds pointers.

    See [PR #1511](https://github.com/goblint/analyzer/pull/1511).

3.  Memory allocated with `malloc` is initialized before reading.

    [C11's N1570][n1570] at J.2 states that

    > The behavior is undefined in the following circumstances:
    >
    > - [...]
    > - The value of the object allocated by the `malloc` function is used (7.22.3.4).

    after a long list of undefined behaviors.

    Goblint does not report reading from uninitialized memory allocated by `malloc`.

    This affects the `base` analysis.

    See [issue #1770](https://github.com/goblint/analyzer/issues/1770).

4.  Array index reads are in bounds.

    [C11's N1570][n1570] at J.2 states that

    > The behavior is undefined in the following circumstances:
    >
    > - [...]
    > - An array subscript is out of range, even if an object is apparently accessible with the given subscript (as in the lvalue expression `a[1][7]` given the declaration `int a[4][5]`) (6.5.6).

    after a long list of undefined behaviors.

    Goblint does not by default report reading from out of bounds array indices.
    Goblint reports out of bounds array index accesses when the `ana.arrayoob` option is enabled.

    This affects the `base` analysis.

    See [issue #1702](https://github.com/goblint/analyzer/issues/1702).

5.  A variable is read or written through a pointer of type `T *` only where it has a sub-object of type `T`.

    [C11's N1570][n1570] at 6.5.7 allows an object to be accessed only through an lvalue of its effective type (or a compatible, qualified, signed or unsigned, character, or containing aggregate or union type).
    A pointer to a member that is converted to a pointer to the enclosing structure (`container_of`) is followed to the whole variable.
    A pointer into a variable that is used at a type the variable does not have there, such as `container_of` applied to the head of an empty list, is taken to point to an allocated block or not to be dereferenced.

    This affects the `region` analysis.

6.  An uninitialized local pointer is not dereferenced.

    Reading it is undefined behavior; the `region` analysis takes it to point nowhere.

    This affects the `region` analysis.

7.  A pointer is not followed if it is

    - rebuilt from a pointer difference,
    - stored as an integer, read back and added to a pointer variable that is null, instead of cast,
    - copied in pieces smaller than a pointer (a hand-written `memcpy`) from one heap block to another, by way of a variable or a buffer of numbers (`c = *p; *q = c`), or through a pointer to another structure type (`q->bytes[i] = p->bytes[i]`),
    - stored as an integer and read as a pointer, or the converse, where only a `void` pointer, a character pointer to a heap block or a pointer to another structure type hides that the memory is used with two types,
    - copied by `memcpy` through character pointers from a pointer member to a number member of another structure of the same type, or
    - printed as text and parsed back (`sprintf` with `%p`, then `sscanf`).

    An address that is stored as an integer and converted back with a cast of the integer or of the pointer to it, a union or `memcpy` is followed.
    So is a pointer that is copied in pieces directly from or to a variable that is declared to hold pointers, unless through a pointer to another structure type.
    Except for copies through a pointer to another structure type, the analysis reports the other copies in pieces where they store into a heap block or into a variable that is declared to hold pointers (`Copy of bytes from memory`).

    The `base` analysis reads a pointer that is not followed as unknown, and the `region` analysis gives no opinion on accesses through it.
    A block that is stored through such a pointer, or whose address leaves the thread in such a way, may be taken as reachable only from the thread that allocated it.

    This affects the `region` analysis.

8.  Library functions with a specification keep no pointer argument beyond the call and copy no pointers, except as the `region` analysis records it from one classification of all specified functions by their C semantics: functions that allocate or return a new copy of an argument (such as `strdup`), that return one of their arguments or a pointer into one (such as `strchr` or `stpcpy`), that store a value through an argument (atomic stores and exchanges), that write through a `T **` argument a pointer into another argument (such as `strtol`, `strtok_r` or `gethostbyname_r`), that keep an argument (such as `pthread_setspecific` or `strtok`), and that return memory of the library (such as `fopen`, `getenv` or `localtime`).
    Read-modify-write builtins (such as `__atomic_fetch_add`) need no entry: an integer argument that holds an address is linked with `#unknown`, the region of everything the analysis does not follow.
    Any other pointer result may point into any argument of pointer type.

    This affects the `region` analysis.

9.  Raw bytes carry a pointer out of or into the program only through a buffer whose static type at the call can hold a pointer: the pointee of the argument's own type with casts stripped, and for a buffer the function writes also the pointee of the declared parameter type.

    A pointer copied into a character or `void` buffer and sent with `write`, or received with `read` into such a buffer and copied out, is not followed: the block it points to may be taken as reachable only from the thread that allocated it.

    This affects the `region` analysis.

10. Storing the address of an allocated block orders the accesses before the store.

    A block is taken as reachable only from the thread that allocated it until its address is stored, whatever the memory order of the store.
    [C11's N1570][n1570] at 7.17.3 gives this order only for a release store that an acquire load reads.
    After a relaxed or an ordinary store the accesses before the store race with the accesses of a thread that reads the address, and these races are not reported.

    This affects the `region` analysis.

11. Every call is a call in the source code.

    The function of the GCC attribute `cleanup` is called where the scope of the variable ends.
    The frontend ignores the attribute, so that call is not analyzed: what the function writes, stores in a global or unlocks is missed.

    This affects all analyses.

12. An address moves only as a value.

    An address that is rebuilt from the branches taken on its bits, or from array elements that its bits select, is not followed: the block it points to may be taken as reachable only from the thread that allocated it.

    This affects the `region` analysis.


[n1570]: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf
