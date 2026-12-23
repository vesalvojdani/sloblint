// NOCRASH: nothing to check in this version
#include <pthread.h>
#include <goblint.h>

extern void unknown(void); // may write all globals that are not static
pthread_once_t once = PTHREAD_ONCE_INIT;

void *t_fun(void *arg) {
  pthread_once(&once, unknown); // writes h in the new version
  return NULL;
}

void check(void) {
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  check();
  return 0;
}
