// PARAM: --enable annotation.goblint_array_domain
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
  return 0;
}
