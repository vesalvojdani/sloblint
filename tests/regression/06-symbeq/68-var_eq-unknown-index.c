// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

int main(void) {
  int a[2];
  a[0] = __VERIFIER_nondet_int();
  a[1] = __VERIFIER_nondet_int();
  int i = __VERIFIER_nondet_int() & 1; // may be 1
  int x = a[i];
  int y = a[0];
  a[1] = __VERIFIER_nondet_int();
  __goblint_check(x == a[i]); // UNKNOWN!
  __goblint_check(y == a[0]);
  return 0;
}
