// NOCRASH: nothing to check in this version
#include <pthread.h>
#include <goblint.h>

extern void *unknown(void *arg); // may write all globals that are not static

void *t_fun(void *arg) {
  pthread_t id;
  pthread_create(&id, NULL, unknown, NULL); // the thread writes h in the new version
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
