// Type-based accesses checked against allocated blocks are still excluded from races by common locks.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
uintptr_t gi;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void *t(void *arg) {
  struct S *p = (struct S *)(gi ^ 0x5a5aUL); // target unknown
  pthread_mutex_lock(&m);
  p->g = 1; // NORACE
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  int *ip = malloc(sizeof(struct S));
  if (!ip) return 1;
  gi = (uintptr_t)ip ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  pthread_mutex_lock(&m);
  ip[1] = 5; // NORACE
  pthread_mutex_unlock(&m);
  pthread_join(id, NULL);
  return 0;
}
