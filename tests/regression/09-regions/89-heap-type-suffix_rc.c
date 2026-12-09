// PARAM: --set ana.activated[+] "'region'"
// The thread reaches the heap struct through an integer, main through the pointer; both write the field g unlocked.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
struct S { int f; int g; };
uintptr_t gi;
void *t(void *arg) {
  struct S *p = (struct S *)gi;
  p->g = 1; // RACE!
  return 0;
}
int main(void) {
  struct S *h = malloc(sizeof(struct S));
  if (!h) return 1;
  gi = (uintptr_t)h;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  h->g = 5; // RACE!
  pthread_join(id, 0);
  return 0;
}
