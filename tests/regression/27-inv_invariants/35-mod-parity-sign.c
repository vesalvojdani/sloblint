// PARAM: --enable ana.int.congruence
// Refining a by "a % 2 != c": a % 2 is -1 for negative odd a, so a is only known to be even after a % 2 != 1 if it is not negative.
#include <goblint.h>

int main() {
  int a;
  if (a % 2 != 1) // all even a and all negative odd a
    __goblint_check(a != -1); // UNKNOWN!

  int b;
  if (b % 2 != -1) // all even b and all positive odd b
    __goblint_check(b != 1); // UNKNOWN!

  int c;
  if (c % 2 != 4) // any c
    __goblint_check(c != 2); // UNKNOWN!

  unsigned int d;
  if (d % 2 != 3) // any d
    __goblint_check(d != 1); // UNKNOWN!

  int e;
  if (e % 2 != 0)
    __goblint_check(e != -2);

  int f;
  if (f >= 0 && f % 2 != 1)
    __goblint_check(f != 3);

  unsigned int g;
  if (g % 2 != 1)
    __goblint_check(g != 3);

  return 0;
}
