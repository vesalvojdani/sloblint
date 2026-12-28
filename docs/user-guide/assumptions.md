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

## Declared assumptions

Where an analysis relies on one of the following assumptions, Goblint prints it as an `[Info][Assumption]` message.
The result is only sound if the assumption holds there.

| Message | Printed at | When it does not hold | Affects |
| --- | --- | --- | --- |
| Write through an unknown pointer is assumed to change no variable or heap memory of the program | assignments and library calls which write through a pointer that may be unknown | the pointer points to a variable, but Goblint has lost track of it, e.g. because it was copied byte by byte | `base` |
| Elements of local arrays are assumed to be written before they are read | functions with a local array in the `trivial` array domain, or in the `unroll` domain if it has more elements than are unrolled | some element is read uninitialized, which is undefined behavior; with `ana.base.arrays.domain` set to `partitioned` the elements are unknown instead, and with `unroll` the unrolled ones | `base` |
| Heap allocation is assumed not to fail | allocations whose result does not include the null pointer, unless `sem.malloc.fail` is enabled | `malloc`, `calloc` or `realloc` returns the null pointer | `base` and all analyses which use its values |
| Access through a pointer to block-scoped local … is assumed to be within the lifetime of its block | accesses through a pointer to a variable declared in an inner block, which CIL moves to the function | the block has ended ([C11's N1570][n1570] at 6.2.4), which is undefined behavior; `memOutOfBounds` instead warns about each such access | `useAfterFree` |
| Threads that read the address of … without synchronization are assumed to see earlier writes to it | assignments of the address of a local to a variable which is not protected by a held mutex, in a multithreaded program | the memory model is weaker than sequential consistency and the address is written and read without release and acquire, e.g. with `volatile` accesses as in the Linux kernel | `escape` and the privatizations |


[n1570]: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1570.pdf
