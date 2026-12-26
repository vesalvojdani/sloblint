// PARAM: --enable ana.int.enums
// Refining b by "a % b == c" as (a - c) / (a / b) is only possible if a / b is not zero: if it is, then c == a and b may be anything with |b| > |a|.
#include <goblint.h>

int main() {
  int x;
  if (x >= 5 && x <= 20) {
    if (8 % x == 8) // x = 9, ..., 20
      __goblint_check(1); // reachable
  }

  int y;
  if (y >= -22 && y <= -14) {
    if (1 % y == 1) // any y
      __goblint_check(1); // reachable
  }

  return 0;
}
