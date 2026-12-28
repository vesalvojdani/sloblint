// PARAM: --enable ana.race.direct-arithmetic
// A type-based access through an unsigned pointer may reach an int variable.
#include <pthread.h>
#include <stdint.h>
int g;
uintptr_t gi;
void *t(void *arg) {
  unsigned *p = (unsigned *)(gi ^ 0x5a5aUL);
  *p = 1; // RACE
  return NULL;
}
int main(void) {
  gi = (uintptr_t)&g ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  g = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
