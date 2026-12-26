// PARAM: --enable ana.int.interval --set sem.int.signed_overflow assume_none
// Shift amounts without a useful bound. The interval of the result must not be computed as a power of two of the amount.
#include <goblint.h>

int main(void) {
  unsigned int u; // unknown
  unsigned long l; // unknown
  int i; // unknown

  unsigned int from_int = 1U << u;
  __goblint_check(from_int == 1); // UNKNOWN!
  unsigned long from_long = 1UL << l / 8;
  __goblint_check(from_long == 1); // UNKNOWN!
  unsigned int zero = 0U << u;
  __goblint_check(zero == 0);
  int sign = -1 << (l / 8);
  __goblint_check(sign == -1); // UNKNOWN!

  if (u < 4) {
    unsigned int small = 1U << u;
    __goblint_check(small >= 1);
    __goblint_check(small <= 8);
  }
  if (u < 32) {
    unsigned int any = 1U << u;
    __goblint_check(any == 0x80000000); // UNKNOWN!
    __goblint_check(5U >> u <= 5);
  }
  if (u >= 1 && u < 32) {
    __goblint_check(5U >> u <= 2);
  }
  if (l / 8 > 0xffffffffff) {
    unsigned long right = 5UL >> (l / 8); // the lower bound of the amount is large, too
  }
  return 0;
}
