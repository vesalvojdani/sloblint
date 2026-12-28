// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
// p = slot[i] with i == 1, then i changes; the write through p races with the thread's write
// to slot[1]->d.
#include <pthread.h>
#include <stdlib.h>
struct s { int d; };
struct s *slot[8];
void *t(void *arg) {
  slot[1]->d = 1; // RACE!
  return 0;
}
int main(void) {
  for (int k = 0; k < 8; k++) slot[k] = malloc(sizeof(struct s));
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  int i = 1;
  struct s *p = slot[i];
  i = 5;
  p->d = 2; // RACE!
  pthread_join(id, 0);
  return i;
}
