// PARAM: --enable ana.int.interval --set ana.base.arrays.domain partitioned
// The array stays partitioned at an unsigned index if the bounds of the index exclude that i + 1 wraps around.
#include <goblint.h>

int main(void) {
  int a[100];
  unsigned int i;
  for (i = 0; i < 100; i++)
    a[i] = 0;
  for (i = 0; i < 99; i++) {
    a[i] = 1;
    __goblint_check(a[i + 1] == 0);
  }
  return 0;
}
