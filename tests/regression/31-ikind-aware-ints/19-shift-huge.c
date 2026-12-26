// PARAM: --enable ana.int.interval --enable ana.int.interval_set --enable ana.int.congruence --set sem.int.signed_overflow assume_none
// Definite and unknown shift amounts that are larger than the number of bits of the type or negative, which is undefined.
// The results must not be computed as powers of two of the amount, and have to stay in the range of the type.
#include <goblint.h>

int main(void) {
  unsigned long l; // unknown
  unsigned long huge = 0xffffffffffUL, max = 0xffffffffffffffffUL;

  if (l == 1) {
    unsigned long left = 1UL << huge;
    left = 1UL << max;
  }
  if (l == 2) {
    unsigned long right = 5UL >> huge;
    right = 5UL >> max;
  }
  if (l == 3) {
    long negative = -0x7fffffffffffffffL;
    int right = 8 >> negative;
    int left = 8 << negative;
  }
  if (l > 0xffffffffffUL) {
    unsigned long left = 1UL << l;
    unsigned long right = 5UL >> l;
  }
  if (l >= 32) {
    int all = 1 << l;
    __goblint_check(all == 0); // UNKNOWN
  }
  if (l >= 31) {
    int most = 5 << l;
    __goblint_check(most == 0); // UNKNOWN
  }

  if (l < 4) {
    __goblint_check((1 << l) >= 1);
    __goblint_check((1 << l) <= 8);
  }
  __goblint_check((0 << (l < 64 ? l : 0)) == 0);
  __goblint_check(1); // reachable
  return 0;
}
