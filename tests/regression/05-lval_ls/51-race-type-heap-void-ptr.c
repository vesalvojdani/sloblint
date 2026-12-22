// The struct S* is assigned through a void**, so it points to a block of type void.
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
  struct S *q;
  *(void **)&q = p;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  q->g = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
