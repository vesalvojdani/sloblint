// PARAM: --set ana.activated[+] "'region'"
// memcpy copies a fresh pointer into the global g; main's write through p races with the
// thread's write through g.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct s { int x; };
struct s *g;
void *t(void *arg) {
  g->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *p = malloc(sizeof(struct s));
  memcpy(&g, &p, sizeof p);
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  p->x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
