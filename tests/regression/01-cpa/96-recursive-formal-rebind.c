// The call f(1, 2, &n) makes the depth-1 n one weakly updated cell with the depth-0 n.
// The call f(2, 5, 0) reaches no outer copy of n, so its n is a cell of its own,
// and its value 5 must not be copied back over the depth-1 n, which is 2.
#include <goblint.h>

void f(int d, int n, int *pn) {
  if (d == 0)
    f(1, 2, &n);
  else if (d == 1) {
    f(2, 5, 0);
    __goblint_check(n == 2); // UNKNOWN
    __goblint_check(n != 5); // UNKNOWN
  }
  else
    __goblint_check(n == 5);
}

int main(void) {
  f(0, 3, 0);
  return 0;
}
