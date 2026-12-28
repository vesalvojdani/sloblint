// PARAM: --set ana.activated[+] region
// main publishes a fresh block with __sync_lock_test_and_set; the thread reads it with
// __sync_val_compare_and_swap and writes to it.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct pl *g;
void *t(void *a) {
  struct pl *q = 0;
  for (long i = 0; i < 200000000 && !q; i++)
    q = __sync_val_compare_and_swap(&g, 0, 0);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *p = malloc(sizeof(struct pl));
  __sync_lock_test_and_set(&g, p);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
