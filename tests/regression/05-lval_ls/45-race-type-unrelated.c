// PARAM: --enable ana.race.different-types
// Two type-based accesses at unrelated struct types may reach the same allocated block.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
struct T { int h; int k; };
uintptr_t gi;

void *t(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  p->g = 1; // RACE
  return NULL;
}

int main(void) {
  void *b = malloc(sizeof(struct S));
  if (!b) return 1;
  gi = (uintptr_t)b ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  struct T *q = (struct T *)(gi ^ 0x5a5aUL); // target unknown
  q->k = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
