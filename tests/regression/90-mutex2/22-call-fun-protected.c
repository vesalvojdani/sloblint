// PARAM: --set ana.base.privatization protection-read
// fp is only read by the call in main.
// All writes of fp also hold the mutex own, so protection-read does not publish f when m is unlocked, unless main is known to read fp without own.
#include <pthread.h>
#include <goblint.h>

void (*fp)(void);
int called;
pthread_mutex_t own = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void f(void) {
  called = 1;
}

void *t_fun(void *arg) {
  pthread_mutex_lock(&own);
  pthread_mutex_lock(&m);
  fp = f;
  pthread_mutex_unlock(&m);
  while (1) {}
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&m);
  fp();
  pthread_mutex_unlock(&m);
  __goblint_check(called == 0); // UNKNOWN!
  return 0;
}
