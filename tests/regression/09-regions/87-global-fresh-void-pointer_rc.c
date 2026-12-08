// PARAM: --set ana.activated[+] "'region'"
// A void * global holds fresh heap memory; both threads write through it unlocked.
#include <pthread.h>
#include <stdlib.h>
void *g;
void *t(void *arg) {
  *(int *)g = 1; // RACE!
  return 0;
}
int main(void) {
  g = malloc(sizeof(int));
  if (!g) return 1;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  *(int *)g = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
