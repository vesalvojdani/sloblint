#include <pthread.h>
#include <goblint.h>

extern int h;
extern void unknown(void); // may write all globals that are not static

void *t_fun(void *arg) {
  unknown(); // writes h in the new version
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  __goblint_check(h == 1); // UNKNOWN!
  return 0;
}
