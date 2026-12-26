// PARAM: --enable ana.int.interval
// Refining x by "x * v == c" with odd v: where the product cannot overflow, x is c / v, also if c is not a single value.
#include <goblint.h>

int main() {
  unsigned int x, y;
  if (x <= 100U && y <= 10U) {
    if (3U * x == y)
      __goblint_check(x <= 3U);
    if (x * 3U == y)
      __goblint_check(x <= 3U);
  }

  int s, t;
  if (s >= -100 && s <= 100 && t >= -10 && t <= 10) {
    if (-3 * s == t) {
      __goblint_check(s >= -3);
      __goblint_check(s <= 3);
    }
  }

  return 0;
}
