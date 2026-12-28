// PARAM: --enable exp.single-threaded
// The depth-1 n escapes through the global g. It is reachable from the globals of the call f(2, 5, 0), although not from its arguments,
// so the depth-2 n and the outer copy are one weakly updated cell, also with exp.single-threaded.
#include <goblint.h>

int *g;

void f(int d, int n, int *pn) {
  if (d == 0)
    f(1, 2, &n);
  else if (d == 1) {
    g = &n;
    f(2, 5, 0);
    __goblint_check(n == 2); // UNKNOWN
  }
  else {
    __goblint_check(g != &n); // UNKNOWN
    __goblint_check(*g == 2); // UNKNOWN
    n = 6;
    __goblint_check(*g == 2); // UNKNOWN
  }
}

int main(void) {
  f(0, 3, 0);
  __goblint_check(1); // reachable
  return 0;
}
