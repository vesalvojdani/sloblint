// PARAM: --set ana.malloc.unique_address_count 1 --enable ana.float.interval
// A field of an allocated block can be written through a pointer to another type than it is read at.
// The accesses through pointers to other types need gcc -fno-strict-aliasing.
#include <stdlib.h>
#include <goblint.h>

struct s {
  int i;
  int a[2];
  long l;
  void *p;
  union {
    int i;
    char c;
  } u;
  float f;
};

int main(void) {
  int r; // rand
  struct s *x = malloc(sizeof(struct s));

  // types of the same size
  *(unsigned int *)&x->i = 5u;
  __goblint_check(x->i == 5);
  *(unsigned int *)&x->i = 4294967295u;
  __goblint_check(x->i == -1);
  *(unsigned int *)&x->a[1] = 3u;
  __goblint_check(x->a[1] == 3);
  *(void **)&x->l = (void *)5;
  __goblint_check(x->l == 5);
  *(long *)&x->p = 5;
  __goblint_check(x->p != 0);

  // a condition at a type of the same size
  x->i = r;
  if (*(unsigned int *)&x->i == 5u)
    __goblint_check(x->i == 5);

  // a write of one byte
  x->i = 0x01020304;
  *(char *)&x->i = 5;
  __goblint_check(*(char *)&x->i == 5);
  __goblint_check(x->i == 5); // UNKNOWN! (fails)
  x->u.i = 0x01020304;
  *(char *)&x->u.i = 5;
  if (x->u.i != 5)
    __goblint_check(1); // reachable

  // a condition on one byte
  x->i = r;
  if (*(char *)&x->i == 5)
    __goblint_check(x->i == 5); // UNKNOWN!

  // the bytes of an int that are read as a float
  *(int *)&x->f = 0x3f800000; // 1.0f
  if (x->f < 2.0f)
    __goblint_check(1); // reachable
  float *f = malloc(sizeof(float));
  *(int *)f = 0x3f800000;
  if (*f < 2.0f)
    __goblint_check(1); // reachable
  return 0;
}
