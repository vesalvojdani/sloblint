// PARAM: --enable ana.race.direct-arithmetic --enable ana.race.different-types
// Type-based accesses through a char pointer are still excluded from races with variables by common locks.
#include <pthread.h>
#include <stdint.h>
struct T { int h; int k; };
struct T gt;
uintptr_t gi;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  char *p = (char *)(gi ^ 0x5a5aUL);
  pthread_mutex_lock(&m);
  *p = 1; // NORACE
  pthread_mutex_unlock(&m);
  return NULL;
}
int main(void) {
  gi = (uintptr_t)&gt.k ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  pthread_mutex_lock(&m);
  gt.k = 5; // NORACE
  pthread_mutex_unlock(&m);
  pthread_join(id, NULL);
  return 0;
}
