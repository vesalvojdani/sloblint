// PARAM: --set ana.base.privatization lock
#include <pthread.h>
#include <goblint.h>

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int data;

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  data = 3;
  __goblint_check(data == 3); // UNKNOWN! (main writes data without the mutex)
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&m);
  data = pthread_mutex_unlock(&m);

  pthread_join(id, NULL);
  return 0;
}
