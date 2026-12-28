// PARAM: --set ana.activated[+] region
// A pointer to a fresh block is returned as an integer field of a struct and copied from
// there into a global integer, through which the thread reaches the block.
#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
struct pl { int v; };
struct box { uintptr_t l; };
uintptr_t gl;
struct box mk(struct pl *p) {
  struct box b;
  b.l = (uintptr_t)p;
  return b;
}
void *t(void *a) {
  struct pl *q = (struct pl *)gl;
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  struct pl *p = malloc(sizeof(struct pl));
  struct box s = mk(p);
  gl = s.l;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
