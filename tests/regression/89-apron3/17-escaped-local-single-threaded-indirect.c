// SKIP PARAM: --set ana.activated[+] apron --enable ana.sv-comp.functions --enable exp.single-threaded
#include <goblint.h>

static int **target;

static void modify(void) {
  **target = __VERIFIER_nondet_int();
}

int main(void) {
  int left = __VERIFIER_nondet_int();
  int right = left;
  int *pointer = 0;
  target = &pointer;
  pointer = &right; // right escapes through pointer, which has escaped

  modify();
  __goblint_check(left == right); // UNKNOWN!
}
