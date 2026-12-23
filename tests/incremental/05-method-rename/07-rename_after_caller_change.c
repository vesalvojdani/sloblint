#include <pthread.h>
// CRAM
int glob;

void foo(void) {
}

void *worker(void *arg) {
  foo();
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, worker, NULL);
  glob = 2;
  return 0;
}
