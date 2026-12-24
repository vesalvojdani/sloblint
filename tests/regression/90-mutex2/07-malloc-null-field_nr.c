// PARAM: --enable sem.malloc.fail
// Each thread has its own block. The result of malloc is not tested: a null pointer plus the offset of a field must not
// count as an access to an unknown address, which could be any struct s.
#include <pthread.h>
#include <stdlib.h>

struct s {
  int first;
  int second;
};

void *t_fun(void *arg) {
  struct s *p = malloc(sizeof(struct s));
  p->first = 1; // NORACE
  p->second = 2; // NORACE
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
