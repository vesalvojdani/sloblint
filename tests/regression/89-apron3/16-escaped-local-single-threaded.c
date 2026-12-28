// SKIP PARAM: --set ana.activated[+] apron --enable ana.sv-comp.functions --enable exp.single-threaded
#include <goblint.h>

static int *target;

static void modify(void) {
  *target = __VERIFIER_nondet_int();
}

static void increment(void) {
  *target = *target + 1;
}

int main(void) {
  int left = __VERIFIER_nondet_int();
  int right = left;
  target = &right;

  modify();
  __goblint_check(left == right); // UNKNOWN!

  right = 0;
  increment();
  __goblint_check(right == 1);
  __goblint_check(right == 0); // FAIL
}
