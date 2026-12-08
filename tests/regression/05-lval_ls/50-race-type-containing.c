// PARAM: --enable ana.race.different-types
// Type-based accesses at a struct type and at a struct type containing it may reach the same allocated block at offsets that do not line up.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int g; };
struct U { int x; struct S s; };
uintptr_t gi;

void *t(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  p->g = 1; // RACE
  return NULL;
}

int main(void) {
  void *b = malloc(64);
  if (!b) return 1;
  gi = (uintptr_t)b ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  struct U *q = (struct U *)(gi ^ 0x5a5aUL); // target unknown
  q->x = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
