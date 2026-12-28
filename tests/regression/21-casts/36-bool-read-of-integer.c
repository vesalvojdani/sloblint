// A read at _Bool gives the lowest byte of an integer, not the integer converted to _Bool, which is 1 for 256.
// The values in the comments are those of a little-endian target.
#include <stdlib.h>
#include <goblint.h>

int main(void) {
  int x = 256;
  _Bool *p = (_Bool *)&x;
  __goblint_check(*p); // UNKNOWN! (it is 0)
  int r = 0;
  if (*p)
    r = 1;
  else
    r = 2;
  __goblint_check(r == 1); // UNKNOWN! (it is 2)

  int *h = malloc(sizeof(int));
  if (!h)
    return 0;
  *h = 256;
  __goblint_check(*(_Bool *)h); // UNKNOWN! (it is 0)

  _Bool b = 1;
  __goblint_check(*(unsigned char *)&b == 1);
  return 0;
}
