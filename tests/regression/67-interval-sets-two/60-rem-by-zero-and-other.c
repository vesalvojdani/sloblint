// PARAM: --enable ana.int.interval_set
#include <goblint.h>
#include <stdlib.h>

int main() {
  int x = 0, y = -3;
  if (rand())
    x = 2;
  if (rand())
    x = -2;
  if (rand())
    y = 0;
  if (rand()) {
    int r = x % y; // y may be 0
    __goblint_check(r != 0); // UNKNOWN! (fails for x == 0, y == -3)
    if (r == 0)
      __goblint_check(1); // reachable
  }
  unsigned int u = rand(), v = 0;
  if (rand())
    v = 4;
  if (rand())
    __goblint_check(u % v <= 3); // the divisor 0 is ignored, like in [0, 4]
  return 0;
}
