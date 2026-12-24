// PARAM: --enable sem.malloc.fail
// The address of a member of an object that may be at null is passed to a function, which accesses it.
// This is not an access to an unknown object.
#include <pthread.h>
#include <stdlib.h>

struct inner { int x; };
struct s { int first; struct inner second; };

void set(struct inner *in) {
  in->x = 1; // NORACE
}

void *t_fun(void *arg) {
  // each thread has its own block
  struct s *p = malloc(sizeof(struct s));
  set(&p->second);
  free(p);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  t_fun(NULL);
  return 0;
}
