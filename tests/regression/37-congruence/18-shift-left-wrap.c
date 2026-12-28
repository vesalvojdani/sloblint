// PARAM: --enable ana.int.congruence
#include <goblint.h>
#include <stdio.h>

void variable_shift(unsigned int y) {
  if (y < 32 && y % 2 == 1) {
    unsigned int r = 5u << y;
    __goblint_check(r % 10 == 0); // UNKNOWN! (fails for y == 31)
    __goblint_check(r % 2 == 0);
  }
}

void constant_shift(unsigned int x) {
  if (x % 3 == 0) {
    unsigned int r = x << 1;
    __goblint_check(r % 3 == 0); // UNKNOWN! (fails for x == 3221225472u)
    __goblint_check(r % 2 == 0);
  }
}

int main() {
  unsigned int y, x;
  scanf("%u%u", &y, &x);
  variable_shift(y);
  constant_shift(x);
  return 0;
}
