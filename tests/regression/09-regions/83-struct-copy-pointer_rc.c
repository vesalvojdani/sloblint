// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// A struct holding a pointer is overwritten by a copy of another struct; the pointer then aliases gp, which the thread writes.
#include <pthread.h>
#include <stdlib.h>
struct N { int x; };
struct H { struct N *p; };
struct N *gp;
void *t(void *arg) {
  gp->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct H s1, s2;
  gp = malloc(sizeof(struct N));
  s2.p = malloc(sizeof(struct N));
  if (!gp || !s2.p) return 1;
  s1.p = gp;
  s2 = s1;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  s2.p->x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
