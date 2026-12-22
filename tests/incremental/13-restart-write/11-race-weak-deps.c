// Thread functions are only reached via weak dependencies.
#include <pthread.h>

int g;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  g++; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&A);
  g++; // RACE!
  pthread_mutex_unlock(&A);
  return 0;
}
