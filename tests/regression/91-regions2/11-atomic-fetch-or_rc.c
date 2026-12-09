// PARAM: --set ana.activated[+] region
// main publishes a fresh block by OR-ing its address, as an integer, into a global with
// __atomic_fetch_or; the thread loads the integer back and writes through it.
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
struct pl { int v; };
uintptr_t gl;
void *t(void *x) {
  uintptr_t l = __atomic_load_n(&gl, __ATOMIC_SEQ_CST);
  if (l) ((struct pl *)l)->v = 1; // RACE!
  return 0;
}
int main(void) {
  struct pl *p = malloc(sizeof *p);
  __atomic_fetch_or(&gl, (uintptr_t)p, __ATOMIC_SEQ_CST);
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
