// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// Accesses to different members that share memory, with the names of the region analysis.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

union U { int i; struct { short x; short y; } s; } u;
struct B { unsigned a : 3; unsigned b : 29; } bits;
struct S { int f; int g; } whole, wide, *cleared, *separate;
struct S array[4], *element;
struct N { struct N *next; int value; } *head;

void *t_fun(void *arg) {
  u.i = 1; // RACE!
  bits.a = 1; // RACE!
  whole.f = 1; // RACE!
  *(long long *)&wide.f = 1; // RACE!
  cleared->g = 1; // RACE!
  separate->f = 1; // NORACE
  array[1].g = 1; // RACE!
  head->next->value = 1; // RACE!
  return NULL;
}

int main(void) {
  struct S other = {0, 0};
  cleared = calloc(1, sizeof(struct S));
  separate = calloc(1, sizeof(struct S));
  element = array + 1;
  head = calloc(1, sizeof(struct N));
  head->next = calloc(1, sizeof(struct N));
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  u.s.y = 1; // RACE!
  bits.b = 1; // RACE!
  whole = other; // RACE!
  wide.g = 1; // RACE!
  memset(&cleared->f, 0, sizeof(struct S)); // RACE!
  separate->g = 1; // NORACE
  element->g = 1; // RACE!
  struct N zero = {0, 0};
  *head->next = zero; // RACE!
  pthread_join(id, NULL);
  return 0;
}
