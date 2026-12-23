// The thread may still run when main returns and the destructor runs.
#include <pthread.h>

int g;

__attribute__((destructor)) void fini(void) {
  g = 2; // RACE!
}

void *t_fun(void *arg) {
  g = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  return 0;
}
