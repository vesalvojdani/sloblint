// PARAM: --set ana.activated[+] region
// A pointer-to-pointer formal must update the caller's pointed-to variable.
#include <pthread.h>
#include <stdlib.h>

static void allocate(int **out) {
  *out = malloc(sizeof(**out));
}

void *t_fun(void *arg) {
  int *pointer;
  allocate(&pointer);
  *pointer = 1; // NORACE
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, t_fun, NULL);

  int *pointer;
  allocate(&pointer);
  *pointer = 2; // NORACE
  pthread_join(thread, NULL);
  return 0;
}
