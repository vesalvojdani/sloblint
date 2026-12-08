// PARAM: --enable ana.race.direct-arithmetic
// An arithmetic access through a pointer of unknown target is recorded at its type and must be checked against allocated blocks.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

uintptr_t gi;

void *t(void *arg) {
  int *p = (int *)(gi ^ 0x5a5aUL); // target unknown
  *p = 1; // RACE
  return NULL;
}

int main(void) {
  unsigned char *c = malloc(sizeof(int));
  if (!c) return 1;
  gi = (uintptr_t)c ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  c[0] = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
