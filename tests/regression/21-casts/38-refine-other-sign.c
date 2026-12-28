// PARAM: --enable ana.int.interval
// The interval of x contains no value whose bytes are those of the condition, which is seen only at the type of x.
#include <stdlib.h>
#include <goblint.h>

int main(void) {
  unsigned char x = rand() % 2 ? 128 : 4;
  char *p = (char *)&x;
  if (*p == 1) {
    int y = x + 1; // NOWARN (dead code)
    __goblint_check(0); // NOWARN (dead code)
  }

  unsigned long long z = rand() % 2 ? 0xffffffffffffffff : 256;
  long long *q = (long long *)&z;
  if (*q == 1) {
    __goblint_check(z == 1); // NOWARN (dead code)
  }
  __goblint_check(z != 1);
  return 0;
}
