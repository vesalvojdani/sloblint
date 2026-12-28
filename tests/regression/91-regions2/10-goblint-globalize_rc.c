// PARAM: --set ana.activated[+] region
// __goblint_globalize makes a fresh block reachable by other threads; the thread writes
// through a pointer returned by a function without definition, which may be that block.
#include <pthread.h>
#include <stdlib.h>
#include <goblint.h>
struct s { int v; };
struct s *other(void);
void *t(void *a) {
  struct s *q = other();
  q->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_t id;
  struct s *p = malloc(sizeof(struct s));
  __goblint_globalize(p);
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  return 0;
}
