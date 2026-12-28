// PARAM: --set ana.base.privatization protection-read
// Like 22-call-fun-protected, but main may also call a library function.
#include <pthread.h>
#include <stdlib.h>
#include <goblint.h>

void (*fp)(void *) = free;
int called;
pthread_mutex_t own = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void f(void *p) {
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
  fp(NULL);
  pthread_mutex_unlock(&m);
  __goblint_check(called == 0); // UNKNOWN!
  return 0;
}
