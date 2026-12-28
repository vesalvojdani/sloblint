// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct s {
  unsigned b : 2;
  unsigned c;
};

int main(void) {
  unsigned r = __VERIFIER_nondet_int() + 4; // does not fit
  struct s v;
  v.b = r;
  v.c = r;
  __goblint_check(v.b == r); // UNKNOWN!
  __goblint_check(v.c == r);
  return 0;
}
