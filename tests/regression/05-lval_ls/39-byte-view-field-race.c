#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>

// An access through a char pointer into a structure, through pointer arithmetic past one of its fields,
// through a pointer to a larger type than the field, or through a pointer to another structure
// may access other fields than the one its offset names, so it may race with accesses to them.

struct S { int f; int g; };
struct S byte_view;
struct S *heap;
struct S arith;
struct S wide;

struct T { int x; int y; };
struct U { int a; struct T t; };
struct U other;

void *t_fun(void *arg) {
  char *c = (char *)&byte_view;
  c[offsetof(struct S, g)] = 1; // RACE!
  char *h = (char *)heap;
  h[offsetof(struct S, g)] = 1; // RACE!
  char *q = (char *)&arith.f;
  q[offsetof(struct S, g)] = 1; // RACE!
  *(long long *)&wide.f = 1; // RACE!
  ((struct T *)&other)->y = 1; // RACE!
  return NULL;
}

int main(void) {
  heap = malloc(sizeof(struct S));
  if (!heap)
    return 1;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  byte_view.g = 5; // RACE!
  heap->g = 5; // RACE!
  arith.g = 5; // RACE!
  wide.g = 5; // RACE!
  other.t.x = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
