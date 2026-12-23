#include <pthread.h>
// CRAM
int foo;

void set(void) {
  foo = 1;
}

void *worker(void *arg) {
  set();
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, worker, NULL);
  foo = 2;
  return 0;
}
