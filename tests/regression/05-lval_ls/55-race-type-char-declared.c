// PARAM: --enable ana.race.direct-arithmetic --enable ana.race.different-types
// A type-based access through a char pointer may reach any variable, here a field of a struct of another type.
#include <pthread.h>
#include <stdint.h>
struct T { int h; int k; };
struct T gt;
uintptr_t gi;
void *t(void *arg) {
  char *p = (char *)(gi ^ 0x5a5aUL);
  *p = 1; // RACE
  return NULL;
}
int main(void) {
  gi = (uintptr_t)&gt.k ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  gt.k = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
