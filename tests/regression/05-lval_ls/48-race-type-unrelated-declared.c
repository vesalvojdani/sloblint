// CRAM
// Without ana.race.different-types, two type-based accesses at different struct types are assumed not to reach the same memory, and the assumption is declared.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
struct T { int h; int k; };
uintptr_t gi;

void *t(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  p->g = 1;
  return NULL;
}

int main(void) {
  void *b = malloc(sizeof(struct S));
  if (!b) return 1;
  gi = (uintptr_t)b ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  struct T *q = (struct T *)(gi ^ 0x5a5aUL); // target unknown
  q->k = 5;
  pthread_join(id, NULL);
  return 0;
}
