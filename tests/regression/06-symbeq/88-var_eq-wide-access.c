// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

typedef long long __attribute__((may_alias)) wide;

int main(void) {
  int r = __VERIFIER_nondet_int();
  int i = 1;

  int a[2] __attribute__((aligned(8)));
  a[i] = r;
  *(wide *) a = 0; // writes both elements
  __goblint_check(a[i] == r); // UNKNOWN!

  a[0] = r;
  a[i] = r;
  wide x = *(wide *) a; // reads both elements
  a[1] = r ^ 1;
  __goblint_check(x == *(wide *) a); // UNKNOWN!

  a[i] = r;
  *(int *) a = 0;
  __goblint_check(a[i] == r);

  int b[i + 1]; // size of array is unknown
  b[i] = r;
  __goblint_check(b[i] == r);
  return 0;
}
