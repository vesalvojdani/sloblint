// PARAM: --enable ana.int.interval --enable ana.int.congruence --set ana.base.arrays.domain partitioned
// FIXPOINT
// The array o is partitioned at its last index, so the part behind it has no elements.
// A write at an unknown index has to leave this part as it is, like joins do.
#include <stdlib.h>
struct t1 { int a; unsigned int b; unsigned int c[3]; };
struct t0 { unsigned int f : 4; struct t1 s; int *p; };
int g;
struct t0 o[3];
int main(void) {
  o[0].p = &g;
  o[1].s.a = 4;
  o[2].s.c[2] = 3;
  unsigned int *p = (unsigned int *)((char *)&o[0] + 16);
  int n = rand() % 6;
  for (unsigned int *q = p; q < p + n; q++)
    *q = 62;
  return 0;
}
