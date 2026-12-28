// PARAM: --enable ana.race.direct-arithmetic
// A type-based access through a const int pointer may reach an int variable.
#include <pthread.h>
#include <stdint.h>
int g;
int sink;
uintptr_t gi;
void *t(void *arg) {
  const int *p = (const int *)(gi ^ 0x5a5aUL);
  sink = *p; // RACE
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
