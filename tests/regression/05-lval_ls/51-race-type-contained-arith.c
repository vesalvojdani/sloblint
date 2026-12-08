// PARAM: --enable ana.race.different-types --enable ana.race.direct-arithmetic
// A type-based access at int may reach a field of another type in a struct that contains an int elsewhere.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { long h; int g; };
uintptr_t gi;

void *t(void *arg) {
  int *p = (int *)(gi ^ 0x5a5aUL); // target unknown
  *p = 1; // RACE
  return NULL;
}

int main(void) {
  void *b = malloc(64);
  if (!b) return 1;
  gi = (uintptr_t)b ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  struct S *q = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  q->h = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
