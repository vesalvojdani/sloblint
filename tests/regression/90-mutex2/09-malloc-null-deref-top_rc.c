// PARAM: --enable sem.malloc.fail --set sem.null-pointer.dereference assume_top
// Like 07, but dereferencing null is not assumed away: a null pointer plus an offset is an unknown address.
#include <pthread.h>
#include <stdlib.h>

struct s {
  int first;
  int second;
};

void *t_fun(void *arg) {
  struct s *p = malloc(sizeof(struct s));
  p->second = 2; // RACE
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
