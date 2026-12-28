// An access through a pointer of unknown target is recorded by type and must be checked against allocated blocks, whatever their variable's type.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
uintptr_t gi;
uintptr_t gc;

void *t(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  p->g = 1; // RACE
  struct S *q = (struct S *)(gc ^ 0x5a5aUL); // target unknown
  q->f = 1; // RACE
  return NULL;
}

int main(void) {
  int *ip = malloc(sizeof(struct S));
  char *cp = malloc(sizeof(struct S));
  if (!ip || !cp) return 1;
  gi = (uintptr_t)ip ^ 0x5a5aUL;
  gc = (uintptr_t)cp ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  ip[1] = 5; // RACE
  cp[0] = 5; // RACE
  pthread_join(id, NULL);
  return 0;
}
