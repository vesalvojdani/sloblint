// PARAM: --set ana.malloc.unique_address_count 1
// An allocated block that holds one integer has no type of its own, so it can be written at one type and refined at another.
#include <stdlib.h>
#include <goblint.h>

int main(void) {
  int r; // rand
  int *p = malloc(sizeof(int));
  *p = r;
  if (*(unsigned int *)p == 5u)
    __goblint_check(*p == 5);
  if (*(unsigned int *)p == 4294967295u)
    __goblint_check(*p == -1);

  char *c = malloc(1);
  *c = r;
  if (*(unsigned char *)c == 200)
    __goblint_check(*(unsigned char *)c == 200);

  // a condition on the whole block, of which one byte was written
  int *q = calloc(1, sizeof(int));
  *(char *)q = r;
  if (*q == 200)
    __goblint_check(1); // reachable
  return 0;
}
