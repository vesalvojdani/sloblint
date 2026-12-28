#include <pthread.h>
#include <stddef.h>

// An index outside the bounds of an array is pointer arithmetic out of that array,
// so the access may race with accesses to the fields around it.

struct S { char a[4]; int b; };
struct S s;

struct C { int c[2]; int d; };
struct C t;

struct P { int prev; int arr[2]; };
struct P ps;

void *t_fun(void *arg) {
  char *q = (char *)&s;
  q[offsetof(struct S, b)] = 1; // RACE!
  t.c[2] = 1; // RACE!
  int *r = &ps.arr[0];
  r[-1] = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  s.b = 5; // RACE!
  t.d = 5; // RACE!
  ps.prev = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
