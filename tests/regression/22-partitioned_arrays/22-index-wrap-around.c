// PARAM: --enable ana.int.interval --set ana.base.arrays.domain partitioned
// An unsigned index that wraps around does not move by one element.
#include <stdlib.h>
#include <goblint.h>

void decrement(void) {
  int a[10];
  unsigned int i;
  for (i = 0; i < 10; i++)
    a[i] = 1;
  i = rand() ? 0 : 1;
  a[i] = 5;
  i--;
  if (i > 100) // was 0
    __goblint_check(a[0] == 1); // UNKNOWN (a[0] is 5)
}

void increment(void) {
  int a[10];
  unsigned int i;
  for (i = 0; i < 10; i++)
    a[i] = 1;
  i = 0;
  a[i] = 5;
  do
    i++;
  while (rand());
  if (i < 10) // may be 0 again
    __goblint_check(a[i] == 1); // UNKNOWN (a[0] is 5)
}

void in_range(void) {
  int a[10];
  unsigned int i;
  for (i = 0; i < 10; i++)
    a[i] = 1;
  for (i = 9; i > 0; i--) {
    a[i] = 5;
    __goblint_check(a[i - 1] == 1);
  }
}

int main(void) {
  decrement();
  increment();
  in_range();
  return 0;
}
