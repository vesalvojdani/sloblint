// The thread function changes, but its creator only has a weak dependency on it.
#include <pthread.h>

int g;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  g++; // NORACE
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&A);
  g++; // NORACE
  pthread_mutex_unlock(&A);
  return 0;
}
