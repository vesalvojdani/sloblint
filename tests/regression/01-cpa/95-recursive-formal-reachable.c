// The recursive call f(1, &n) reaches the caller's copy of the formal n through pn.
// The callee's formal n and that outer copy are one weakly updated cell, which holds both 1 and 2.
#include <goblint.h>

void f(int n, int *pn) {
  if (n == 2)
    f(1, &n);
  else {
    __goblint_check(1); // reachable
    __goblint_check(n == 1); // UNKNOWN
  }
  if (pn)
    __goblint_check(*pn == 2); // UNKNOWN
}

int main(void) {
  f(2, 0);
  __goblint_check(1); // reachable
  return 0;
}
