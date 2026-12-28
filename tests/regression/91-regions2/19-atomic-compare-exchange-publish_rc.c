// PARAM: --set ana.activated[+] region
// main publishes a fresh block into a global with __atomic_compare_exchange_n; the thread
// loads the pointer and writes through it.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct pl *gp;
void *t(void *x) {
  struct pl *q = __atomic_load_n(&gp, __ATOMIC_SEQ_CST);
  if (q) q->v = 1; // RACE!
  return 0;
}
int main(void) {
  struct pl *p = malloc(sizeof *p);
  struct pl *expected = 0;
  __atomic_compare_exchange_n(&gp, &expected, p, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
