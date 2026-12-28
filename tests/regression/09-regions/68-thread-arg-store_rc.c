// PARAM: --set ana.activated[+] "'region'" --set ana.activated[+] "'threadJoins'"
// A thread stores gk into the block of gp through its argument; main later loads that
// pointer through h->n and races with the thread writing through gk.
#include <pthread.h>
#include <stdlib.h>
struct s { int x; struct s *n; };
struct s *gp, *gk;
void *link(void *arg) {
  struct s *a = arg;
  a->n = gk;
  return 0;
}
void *t(void *arg) {
  gk->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *h = malloc(sizeof(struct s));
  gp = h;
  struct s *k = malloc(sizeof(struct s));
  gk = k;
  pthread_t id1, id2;
  pthread_create(&id1, 0, link, h);
  pthread_join(id1, 0);
  pthread_create(&id2, 0, t, 0);
  struct s *m = h->n;
  m->x = 2; // RACE!
  pthread_join(id2, 0);
  return 0;
}
