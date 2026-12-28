// PARAM: --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 1 --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int(void);

int main(void) {
  int a[2] = {0, 0};
  int i = __VERIFIER_nondet_int() != 0; // 0 or 1

  a[i] = 5;
  __goblint_check(a[0] == 5); // UNKNOWN!
  __goblint_check(a[0] == 0); // UNKNOWN!
  return 0;
}
