// The block is allocated and freed as void*, but accessed as struct S*, also through a pointer of unknown target.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
uintptr_t gi;

void *t_fun(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL);
  p->g = 1; // RACE!
  return NULL;
}

int main(void) {
  void *p = malloc(sizeof(struct S));
  gi = (uintptr_t)p ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  ((struct S *)p)->g = 5; // RACE!
  pthread_join(id, NULL);
  free(p); // TODO NORACE (after the join, needs threadJoins)
  return 0;
}
