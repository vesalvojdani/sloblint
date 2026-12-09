// PARAM: --set ana.activated[+] region
// main publishes a fresh block with __atomic_store_n; the thread loads it with
// __atomic_load_n and writes to it.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct pl *g;
void *t(void *a) {
  struct pl *q = 0;
  for (long i = 0; i < 200000000 && !q; i++)
    q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *p = malloc(sizeof(struct pl));
  __atomic_store_n(&g, p, __ATOMIC_SEQ_CST);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
