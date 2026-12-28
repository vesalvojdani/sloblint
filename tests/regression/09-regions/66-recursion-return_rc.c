// PARAM: --set ana.activated[+] "'region'"
// A recursive function links a fresh block into q->n, which the thread reaches through
// gp->n; the write to the block races with the thread's write.
#include <pthread.h>
#include <stdlib.h>
struct s { int x; struct s *n; };
struct s *gp;
pthread_t id;
void *t(void *arg) {
  gp->n->x = 1; // RACE!
  return 0;
}
void f(struct s *q, int d) {
  if (d == 0) return;
  f(q, d - 1);
  struct s *n = malloc(sizeof(struct s));
  q->n = n;
  pthread_create(&id, 0, t, 0);
  n->x = 2; // RACE!
}
int main(void) {
  struct s *h = malloc(sizeof(struct s));
  gp = h;
  f(gp, 1);
  pthread_join(id, 0);
  return 0;
}
