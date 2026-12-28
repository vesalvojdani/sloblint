// PARAM: --enable annotation.goblint_array_domain --set ana.base.arrays.unrolling-factor 3
// The elements of a local array that uses the trivial array domain start without a value,
// and after the first write to an element the domain no longer records which elements were written.
// Reading an element relies on the elements being written before they are read, which a function with such an array declares.
#include <stddef.h>
#include <goblint.h>

struct obj { int state; };
struct obj o;
struct obj *g[2];

void partitioned(void) { // NOWARN (the partitioned domain starts elements as unknown values)
  struct obj *d[2] __attribute__((goblint_array_domain("partitioned")));
  d[1] = &o;
  struct obj *q = d[1];
}

void unrolled(void) { // NOWARN (all elements are unrolled and start as unknown values)
  int e[3] __attribute__((goblint_array_domain("unroll")));
  e[2] = 1;
  __goblint_check(e[1] == 1); // UNKNOWN!
}

void partly_unrolled(void) { // WARN (the elements after the third one start without a value)
  int f[9] __attribute__((goblint_array_domain("unroll")));
  f[8] = 1;
  __goblint_check(f[1] == 1); // UNKNOWN!
  __goblint_check(f[7] == 1); // holds only under the assumption
}

int main(void) { // WARN (assumption for a and b)
  struct obj *a[2];
  for (int i = 1; i < 2; i++)
    a[i] = &o;
  // a[0] is never written.
  for (int i = 0; i < 2; i++) {
    struct obj *p = a[i];
    __goblint_check(p != NULL); // holds only under the assumption
  }
  struct obj *b[2];
  // No element of b is written.
  int s = b[1]->state;

  // Read on its own, the missing int becomes an unknown int.
  int c[2];
  int x = c[0];
  __goblint_check(x == 0); // UNKNOWN!

  struct obj *h = g[0]; // NOWARN (global arrays are initialized)
  partitioned();
  unrolled();
  partly_unrolled();
  return 0;
}
