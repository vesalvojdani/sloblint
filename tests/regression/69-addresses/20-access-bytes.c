// PARAM: --enable ana.int.interval --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 4
// An access changes and reads all bytes that it covers, also if the object at the address is smaller or has another type.
#include <goblint.h>
#include <stddef.h>
#include <stdlib.h>

struct s { char c; char d; short e; int k; int a[3]; int l; };
struct words { int w[2]; int x; int y; };
struct other { int u; int v; };
struct pair { int first; int second; } pairs[2];
struct outer { struct pair p[2]; int after; } g;

int compare(const void *x, const void *y) {
  int i = *(const int *)x;
  __goblint_check(i <= 4);
  return i - *(const int *)y;
}

int main(void) {
  // wider than the scalar at the address
  struct s s = {1, 2, 3, 4, {5, 6, 7}, 8};
  *(int *)&s.c = -1;
  __goblint_check(s.d == 2); // UNKNOWN!
  __goblint_check(s.e == 3); // UNKNOWN!
  __goblint_check(s.k == 4);
  *(long *)&s.a[1] = 0;
  __goblint_check(s.a[0] == 5);
  __goblint_check(s.a[2] == 7); // UNKNOWN!
  __goblint_check(s.l == 8);
  *(long *)&s.a[2] = 0;
  __goblint_check(s.l == 8); // UNKNOWN!

  // to the end of an array in a struct, where the next member is
  g.after = 1;
  int *q = &g.p[0].first;
  q[4] = 5;
  __goblint_check(g.after == 5);
  q = &g.p[1].first;
  int n = rand() % 4;
  q[n] = 6;
  __goblint_check(g.after == 5); // UNKNOWN!

  // over all of a struct that starts with an array
  struct words w = {{1, 1}, 1, 1};
  int *p = (int *)&w;
  for (int i = 0; i < 4; i++)
    p[i] = 0;
  __goblint_check(w.w[0] == 1); // UNKNOWN!
  __goblint_check(w.x == 1); // UNKNOWN!
  __goblint_check(w.y == 1); // UNKNOWN!

  // members of another struct type
  struct other *o = (struct other *)&w.x;
  o->v = 7;
  __goblint_check(w.y == 7);
  __goblint_check(o->v == 7);

  // the elements of an array through bytes, at an unknown index
  int a[3] = {2, 3, 4};
  unsigned long i = rand();
  size_t size = sizeof(int);
  if (i < 3) {
    int v = *(int *)((char *)a + i * size);
    __goblint_check(v >= 2);
    __goblint_check(v <= 4);
    v = *(int *)((char *)a + (i << 2));
    __goblint_check(v <= 4);
    v = *(int *)((char *)a + i);
    __goblint_check(v <= 4); // UNKNOWN!
  }
  qsort(a, 3, sizeof(int), compare);

  // allocated blocks: the type of a member is that of its field, and unknown bytes keep the known addresses
  struct s *h = malloc(sizeof(struct s));
  if (!h)
    return 0;
  h->k = -1;
  *(char *)&h->k = 1;
  if (h->k)
    __goblint_check(h->k == 1); // UNKNOWN!
  return 0;
}
