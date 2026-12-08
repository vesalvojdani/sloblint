// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
// The members a and b of a pointer union point to the same block; the writes through u.a and
// u.b race.
#include <pthread.h>
#include <stdlib.h>
struct s { int x; };
union { struct s *a; struct s *b; } u;
void *t(void *arg) {
  u.a->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *h = malloc(sizeof(struct s));
  u.a = h;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  u.b->x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
