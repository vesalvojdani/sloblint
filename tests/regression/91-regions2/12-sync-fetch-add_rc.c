// PARAM: --set ana.activated[+] region
// main publishes a fresh block by adding its address, as an integer, to a global with
// __sync_fetch_and_add; the thread reads the integer back and writes through it.
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
struct pl { int v; };
uintptr_t gl;
void *t(void *x) {
  uintptr_t l = __sync_fetch_and_add(&gl, 0);
  if (l) ((struct pl *)l)->v = 1; // RACE!
  return 0;
}
int main(void) {
  struct pl *p = malloc(sizeof *p);
  __sync_fetch_and_add(&gl, (uintptr_t)p);
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
