// PARAM: --enable ana.race.direct-arithmetic
// A type-based access through a pointer to the underlying integer type of an enum may reach an enum variable.
#include <pthread.h>
#include <stdint.h>
enum E { A, B };
enum E g;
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
  g = B; // RACE
  pthread_join(id, NULL);
  return 0;
}
