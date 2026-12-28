// PARAM: --set ana.activated[+] "'region'"
// A pointer first bound to fresh memory is reassigned through an integer round trip to &shared; the write through it races with the thread writing shared.x.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
struct T { int x; int y; };
struct T shared;
void *t(void *arg) {
  shared.x = 1; // RACE!
  return 0;
}
int main(void) {
  struct T *q = &shared;
  struct T *p = malloc(sizeof(struct T));
  if (!p) return 1;
  p = (struct T *)((uintptr_t)q & ~(uintptr_t)3);
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  p->x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
