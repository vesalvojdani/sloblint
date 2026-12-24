// PARAM: --enable sem.malloc.fail
// Like 07, with pointer arithmetic on the pointer that may be null.
#include <pthread.h>
#include <stdlib.h>

struct s {
  int first;
  int second;
};

void *t_fun(void *arg) {
  struct s *p = malloc(10 * sizeof(struct s));
  for (int i = 0; i < 10; i++)
    p[i].first = i; // NORACE
  (p + 3)->second = 1; // NORACE
  *(int *)((char *)p + sizeof(int)) = 2; // NORACE
  free(p);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  t_fun(NULL);
  pthread_join(id, NULL);
  return 0;
}
