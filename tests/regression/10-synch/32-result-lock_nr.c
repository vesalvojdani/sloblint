#include <pthread.h>
#include <goblint.h>

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int err = 5;

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  err = 5; // NORACE
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  err = pthread_mutex_lock(&m); // NORACE (written after the lock)
  __goblint_check(err == 0);
  pthread_mutex_unlock(&m);

  pthread_join(id, NULL);
  return 0;
}
