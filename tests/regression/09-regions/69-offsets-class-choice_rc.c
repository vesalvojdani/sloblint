// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
// The partition has the classes {c.a, g1} and {c.b, g2}; r = p->b through p = &c points
// into g2's block, so the write through r races with the thread's write through g2.
#include <pthread.h>
#include <stdlib.h>
struct s { int d; };
struct pair { struct s *a; struct s *b; } c;
struct s *g1, *g2;
void *t(void *arg) {
  g2->d = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *h1 = malloc(sizeof(struct s));
  g1 = h1;
  struct s *h2 = malloc(sizeof(struct s));
  g2 = h2;
  c.a = g1;
  c.b = g2;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  struct pair *p = &c;
  struct s *r = p->b;
  r->d = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
