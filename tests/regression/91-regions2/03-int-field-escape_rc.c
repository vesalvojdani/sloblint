// PARAM: --set ana.activated[+] region
// A pointer to a fresh block is stored as an integer in a field of a local struct and copied
// from there into a global integer, through which the thread reaches the block.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
struct box { long l; };
long gl;
void *t(void *a) {
  struct pl *q = (struct pl *)gl;
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  struct pl *p = malloc(sizeof(struct pl));
  struct box s;
  s.l = (long)p;
  gl = s.l;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
