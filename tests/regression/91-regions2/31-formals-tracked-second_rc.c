// PARAM: --set ana.activated[+] region
// main passes one fresh block to both formals of launch, which publishes the first, an address-taken
// formal, and writes through the second, a tracked formal; the thread writes through the global.
#include <pthread.h>
#include <stdlib.h>
int *g;
void *t(void *a) {
  *g = 1; // RACE!
  return 0;
}
void launch(int *first, int *second) {
  int **slot = &first;
  g = *slot;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  *second = 2; // RACE!
  pthread_join(th, 0);
}
int main() {
  int *p = malloc(sizeof *p);
  if (p)
    launch(p, p);
  return 0;
}
