// PARAM: --enable ana.race.direct-arithmetic --enable ana.race.different-types
// A read through a char pointer of unknown target cannot reach a global whose address is never taken: no pointer into it exists.
#include <pthread.h>
#include <stdint.h>
struct T { int h; int k; };
struct T gt;
char buf[4];
uintptr_t gi;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  pthread_mutex_lock(&m);
  gt.k = 5; // NORACE
  pthread_mutex_unlock(&m);
  return NULL;
}
int main(void) {
  gi = (uintptr_t)buf ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  char *p = (char *)(gi ^ 0x5a5aUL);
  char c = *p; // NORACE
  pthread_join(id, NULL);
  return 0;
}
