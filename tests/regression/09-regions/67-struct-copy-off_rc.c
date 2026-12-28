// PARAM: --set ana.activated[+] "'region'"
// s2 = s1 copies a struct holding gp; the store s2.p->n = q links q with gp's region, so the
// write through q races with the thread's write through gp->n.
#include <pthread.h>
#include <stdlib.h>
struct s { int x; struct s *n; };
struct pr { struct s *p; };
struct s *gp;
void *t(void *arg) {
  gp->n->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *h = malloc(sizeof(struct s));
  gp = h;
  struct pr s1, s2;
  s1.p = gp;
  s2 = s1;
  struct s *q = malloc(sizeof(struct s));
  s2.p->n = q;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  q->x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
