#include <pthread.h>
#include <stddef.h>
// Races through pointers that a thread moved to the next member: to the end of an array, through a pointer to another struct type, and wider than an element.

struct A { int x[2]; int y; int z; } a;
struct B { int u; int v; int w; } b;
struct C { long p; int q; };
struct D { short s[4]; int t; int u; } d;

void *t_fun(void *arg) {
  int *p = &a.x[1];
  p += 1;
  *p = 1; // RACE!
  ((struct C *)&b.u)->q = 1; // RACE!
  int *w = (int *)&d.s[3];
  *w = 1; // RACE!
  *(int *)&d.s[1] = 1; // NORACE
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  a.y = 2; // RACE!
  a.z = 2; // NORACE
  b.w = 2; // RACE!
  b.v = 2; // NORACE
  d.t = 2; // RACE!
  d.u = 2; // NORACE
  pthread_join(id, NULL);
  return 0;
}
