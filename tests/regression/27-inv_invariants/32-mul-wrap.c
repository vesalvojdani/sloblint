// PARAM: --enable ana.int.interval
// Refining x by "x * v == c" with odd v: where the product may wrap around, x is c times the inverse of v (mod 2^n), not c / v.
#include <goblint.h>

int main() {
  unsigned int x;
  if (3U * x == 2U) // only x = 1431655766, since 3 * 1431655766 == 2^32 + 2
    __goblint_check(x == 1431655766U);

  unsigned int y;
  if (y == 3597405279U) {
    if (6U * y == 109595194U) // 6 * 3597405279 == 5 * 2^32 + 109595194
      __goblint_check(1); // reachable
  }

  unsigned long z;
  if (5UL * z == 1UL) // z is the inverse of 5 (mod 2^64)
    __goblint_check(z == 14757395258967641293UL);

  unsigned int u;
  if (u <= 1431655766U) { // the least upper bound at which 3U * u may wrap around
    if (3U * u == 2U)
      __goblint_check(u == 1431655766U);
  }

  // By default, signed overflow is not assumed to be absent.
  int s;
  if (3 * s == 2) // s = 1431655766, if signed overflow wraps around
    __goblint_check(s != 0);

  int t;
  if (3 * t == -6)
    __goblint_check(t == -2);

  return 0;
}
