#include <pthread.h>
#include <goblint.h>

pthread_once_t once = PTHREAD_ONCE_INIT;
int g;

void init(void) {
}

void *t_fun(void *arg) {
  g = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  int r = 7;
  r = pthread_once(&once, init);
  __goblint_check(r == 7); // UNKNOWN!

  pthread_create(&id, NULL, t_fun, NULL);
  g = pthread_once(&once, init); // RACE!

  pthread_join(id, NULL);
  return 0;
}
