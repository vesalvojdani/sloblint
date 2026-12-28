// PARAM: --set ana.activated[+] apron
// NOCRASH
// In the inner call, x stands for both copies: the argument 1 must not replace the outer 2.
#include <goblint.h>

static void f(int x, int *outer) {
  if (outer) {
    __goblint_check(*outer == 2); // UNKNOWN
    __goblint_check(*outer <= 2);
    __goblint_check(x >= 1);
  }
  else
    f(1, &x);
}

int main(void) {
  f(2, 0);
  return 0;
}
