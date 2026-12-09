// PARAM: --set ana.activated[+] region
// main passes one fresh block to both formals of helper, which publishes the first, an address-taken
// formal, and writes a field through the second, a tracked formal; the thread writes the field through the global.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct pl *g;
void *t(void *a) {
  g->v = 1; // RACE!
  return 0;
}
void helper(struct pl *keep, struct pl *use) {
  struct pl **k = &keep;
  g = *k;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  use->v = 2; // RACE!
  pthread_join(th, 0);
}
int main() {
  struct pl *p = malloc(sizeof *p);
  if (p)
    helper(p, p);
  return 0;
}
