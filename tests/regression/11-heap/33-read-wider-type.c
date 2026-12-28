// An integer that is read from an allocated block at a wider type than it was written at consists of several of the integers that were written.
#include <stdlib.h>
#include <goblint.h>

int main(void) {
  int *p = malloc(sizeof(int));
  unsigned char *c = (unsigned char *)p;
  for (int i = 0; i < sizeof(int); i++)
    c[i] = 1;
  __goblint_check(*p == 1); // UNKNOWN! (fails)
  if (*p != 1)
    __goblint_check(1); // reachable
  if (*p > 255)
    __goblint_check(1); // reachable

  // realloc copies the bytes
  int *q = realloc(p, 2 * sizeof(int));
  __goblint_check(*q == 1); // UNKNOWN! (fails)
  return 0;
}
