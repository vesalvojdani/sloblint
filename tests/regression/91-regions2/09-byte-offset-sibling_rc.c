// PARAM: --set ana.activated[+] region --set exp.region-offsets true
// The thread reaches the member g.y from &g.x by a constant byte offset and writes through
// the pointer stored there, which main also writes through.
#include <pthread.h>
#include <stdlib.h>
#include <stddef.h>
struct pl { int v; };
struct inner { struct pl *p; };
struct two { struct inner x; struct inner y; } g;
void *t(void *a) {
  struct inner *ip = (struct inner *)((char *)&g.x + offsetof(struct two, y));
  ip->p->v = 1; // RACE!
  return 0;
}
int main() {
  g.y.p = malloc(sizeof(struct pl));
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  g.y.p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
