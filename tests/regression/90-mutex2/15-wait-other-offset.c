// pthread_cond_wait gets the mutex through a cast of the struct that contains it. The mutex is held again afterwards.
#include <pthread.h>

struct inner { pthread_mutex_t m; };
struct outer { struct inner in; int k; } s = { { PTHREAD_MUTEX_INITIALIZER } };
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int global, ready;

void *t_fun(void *arg) {
  pthread_mutex_lock(&s.in.m);
  global = 1; // NORACE
  ready = 1; // NORACE
  pthread_cond_signal(&cond);
  pthread_mutex_unlock(&s.in.m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&s.in.m);
  while (!ready) // NORACE
    pthread_cond_wait(&cond, (pthread_mutex_t *) &s);
  global = 2; // NORACE
  pthread_mutex_unlock(&s.in.m);
  pthread_join(id, NULL);
  return 0;
}
