// PARAM: --enable ana.int.interval --enable solvers.td3.space --disable solvers.td3.remove-wpoint
// f is analyzed for i in [0,10] only once the loop in main is narrowed. This happens while the loop head in main is
// evaluated, and the loop head in f is found to be a widening point only then. Values that were cached meanwhile are too low.
#include <goblint.h>

int f(int n) {
  int k = 0, s = 0;
  while (k < 3) {
    if (k == 2) {
      s = n;
      break;
    }
    k++;
  }
  return s;
}

int main(void) {
  int c; // any value
  int i = 0, r = 0, last;
  while (1) {
    last = r;
    r = f(i);
    if (i >= 10 || c)
      break;
    i++;
  }
  __goblint_check(last == 0); // UNKNOWN! (9 if c is 0)
  return 0;
}
