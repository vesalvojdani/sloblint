// PARAM: --enable ana.int.interval --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 5
// Structs that are accessed in objects of another type, and pointers and accesses at an unknown index of an array in a struct.
#include <stdlib.h>
#include <goblint.h>

struct pair { int a; int b; };
struct quad { int a; int b; int c; int d; };
struct mixed { int k; int arr[3]; int z; } m;
struct outer { int p; struct pair q; int r; } o;
struct tail { long first; long arr[3]; } *t;
struct buffer { int before; char bytes[8]; int after; } b = {3, {0}, 4};
int arr[4];

int main() {
  int top, i = 0;

  // a member of a struct in an array
  struct pair *p = (struct pair *)arr;
  p->b = 5;
  __goblint_check(arr[0] == 0);
  __goblint_check(arr[1] == 5);
  __goblint_check(p->b == 5);

  struct quad *q = (struct quad *)m.arr;
  q->d = 6; // behind the array
  __goblint_check(m.z == 6);
  __goblint_check(q->d == 6);
  int *d = &q->d;
  *d = 7;
  __goblint_check(m.z == 7);

  // a whole struct
  struct pair v;
  v.a = 1;
  v.b = 2;
  *(struct pair *)(arr + 2) = v;
  __goblint_check(arr[1] == 5);
  __goblint_check(arr[2] == 0); // UNKNOWN!
  __goblint_check(arr[3] == 0); // UNKNOWN!
  *(struct pair *)&m.arr[2] = v;
  __goblint_check(m.arr[1] == 0); // TODO
  __goblint_check(m.arr[2] == 0); // UNKNOWN!
  __goblint_check(m.z == 7); // UNKNOWN!
  *(struct pair *)&o.q.b = v;
  __goblint_check(o.q.a == 0); // TODO
  __goblint_check(o.q.b == 0); // UNKNOWN!
  __goblint_check(o.r == 0); // UNKNOWN!

  // from an element at an unknown index to the struct around the array
  t = malloc(sizeof(struct tail));
  if (t == NULL)
    return 1;
  t->first = 0;
  if (top)
    i = 1;
  long *e = &t->arr[i];
  long *first = (long *)((char *)e - (i + 1) * sizeof(long));
  *first = 1;
  __goblint_check(t->first == 0); // UNKNOWN!

  // an access at an unknown index is taken to stay in its array
  int j;
  *(int *)&b.bytes[j] = -1;
  __goblint_check(b.bytes[5] == 0); // UNKNOWN!
  __goblint_check(b.before == 3);
  __goblint_check(b.after == 4);
  return 0;
}
