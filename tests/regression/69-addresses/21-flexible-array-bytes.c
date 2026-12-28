// PARAM: --enable ana.int.interval
// Behind a struct that ends in an array without a constant length are the elements of this array, and not another struct.
#include <goblint.h>
#include <stddef.h>
#include <stdlib.h>

struct msg { int len; int kind; char data[]; };
struct zero { int len; int z[0]; };

int main(void) {
  struct msg *m = malloc(sizeof(struct msg) + 16);
  if (!m)
    return 0;
  m->len = 1;
  m->kind = 2;
  m->data[1] = 3;
  *((char *)m + sizeof(struct msg) + 1) = 4;
  __goblint_check(m->data[1] == 3); // UNKNOWN!
  char *p = (char *)(m + 1);
  p[1] = 5;
  __goblint_check(m->data[1] <= 4); // UNKNOWN!
  __goblint_check(m->len == 1);
  __goblint_check(m->kind == 2);
  __goblint_check(p - (char *)m == 8);
  p = m->data;
  struct msg *back = (struct msg *)(p - offsetof(struct msg, data));
  __goblint_check(back->len == 1);
  p[-4] = 7;
  __goblint_check(m->kind == 2); // UNKNOWN!
  __goblint_check(m->len == 1);

  struct zero *z = malloc(sizeof(struct zero) + 8 * sizeof(int));
  if (!z)
    return 0;
  z->z[3] = 1;
  *((int *)z + 4) = 2;
  __goblint_check(z->z[3] == 1); // UNKNOWN!
  return 0;
}
