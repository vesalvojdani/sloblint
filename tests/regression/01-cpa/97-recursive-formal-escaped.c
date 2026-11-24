// The depth-0 n escapes through the global g, so it is in the entry state of the recursive call f(1, 2).
// The callee's formal n and that outer copy are one weakly updated cell, which holds both 2 and 3.
#include <goblint.h>

int *g;

void f(int d, int n) {
  if (d == 0) {
    g = &n;
    f(1, 2);
    __goblint_check(n == 3); // UNKNOWN
  }
  else {
    __goblint_check(n == 2); // UNKNOWN
    __goblint_check(*g == 3); // UNKNOWN
  }
}

int main(void) {
  f(0, 3);
  __goblint_check(1); // reachable
  return 0;
}
