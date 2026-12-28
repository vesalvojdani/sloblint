// PARAM: --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 2 --enable ana.int.interval --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int(void);

int main(void) {
  int a[4] = {0, 0, 0, 0};
  int i = __VERIFIER_nondet_int();
  if (i < 1 || i > 3)
    return 0;

  a[i] = 5; // a[1] is the last unrolled element, a[2] and a[3] are not unrolled
  __goblint_check(a[0] == 0);
  __goblint_check(a[1] == 5); // UNKNOWN!
  __goblint_check(a[1] == 0); // UNKNOWN!

  a[1] = 7;
  __goblint_check(a[1] == 7);
  return 0;
}
