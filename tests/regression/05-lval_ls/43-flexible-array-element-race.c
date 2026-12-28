#include <pthread.h>
#include <stdlib.h>

// Elements of an array without length have one layout, so an access that does not stay in a field
// of an element of a flexible array member or of a variable-length array may race with accesses to
// the other fields of that element.

struct T { int x; int y; };
struct S { long long n; struct T fam[]; };
struct S *p;

struct In { int k; struct { short u; short v; } fam[]; };
struct Out { int a; struct In in; };
struct Out *q;

void *t_fun(void *arg) {
  *(long long *)&p->fam[1].x = 1; // RACE!
  *(int *)&q->in.fam[2].u = 1; // RACE!
  struct T *a = arg;
  *(long long *)&a[1].x = 1; // RACE!
  return NULL;
}

int main(int argc, char **argv) {
  p = malloc(sizeof(struct S) + 4 * sizeof(struct T));
  q = malloc(sizeof(struct Out) + 8 * sizeof(int));
  if (!p || !q)
    return 1;
  int n = argc + 3;
  struct T vla[n];
  pthread_t id;
  pthread_create(&id, NULL, t_fun, vla);
  p->fam[1].y = 5; // RACE!
  q->in.fam[2].v = 5; // RACE!
  vla[1].y = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
