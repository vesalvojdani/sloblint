// PARAM: --set ana.activated[+] region
// main passes one fresh block to both formals of launch, both address-taken; launch publishes the
// first and writes through the second; the thread writes through the global.
#include <pthread.h>
#include <stdlib.h>
int *g;
void *t(void *a) {
  *g = 1; // RACE!
  return 0;
}
void launch(int *first, int *second) {
  int **s1 = &first, **s2 = &second;
  g = *s1;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  **s2 = 2; // RACE!
  pthread_join(th, 0);
}
int main() {
  int *p = malloc(sizeof *p);
  if (p)
    launch(p, p);
  return 0;
}
