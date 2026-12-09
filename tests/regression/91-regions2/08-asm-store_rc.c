// PARAM: --set ana.activated[+] region
// Inline assembly stores a pointer to a fresh block into a global; the thread loads it and
// writes to the block.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct pl *g;
void *t(void *a) {
  struct pl *q = 0;
  for (long i = 0; i < 200000000 && !q; i++)
    q = __atomic_load_n(&g, __ATOMIC_ACQUIRE);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *p = malloc(sizeof(struct pl));
  __asm__ volatile ("movq %1, %0" : "=m"(g) : "r"(p) : "memory");
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
