#include <pthread.h>

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int busy;
int seen;

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  seen = busy; // RACE!
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  busy = pthread_mutex_trylock(&m); // RACE! (written without the mutex if trylock fails)

  pthread_join(id, NULL);
  return 0;
}
