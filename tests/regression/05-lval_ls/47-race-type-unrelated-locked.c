// PARAM: --enable ana.race.different-types
// Type-based accesses at unrelated struct types are still excluded from races by common locks.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct S { int f; int g; };
struct T { int h; int k; };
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
  void *b = malloc(sizeof(struct S));
  if (!b) return 1;
  gi = (uintptr_t)b ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  struct T *q = (struct T *)(gi ^ 0x5a5aUL); // target unknown
  pthread_mutex_lock(&m);
  q->k = 5; // NORACE
  pthread_mutex_unlock(&m);
  pthread_join(id, NULL);
  return 0;
}
