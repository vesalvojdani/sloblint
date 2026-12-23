#include <pthread.h>
#include <goblint.h>

long h = 1;
extern void unknown(void); // may write all globals that are not static

void *t_fun(void *arg) {
  unknown(); // writes h, which has another type in the new version
  return NULL;
}

void check(void) {
  __goblint_check(h == 1); // UNKNOWN!
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  check();
  return 0;
}
