// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
// memset of the whole struct through gp races with the thread's write of the field gp->x.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct s { int x; int y; };
struct s *gp;
void *t(void *arg) {
  gp->x = 1; // RACE!
  return 0;
}
int main(void) {
  struct s *h = malloc(sizeof(struct s));
  gp = h;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  memset(gp, 0, sizeof(struct s)); // RACE!
  pthread_join(id, 0);
  return 0;
}
