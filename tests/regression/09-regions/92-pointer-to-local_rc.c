// PARAM: --set ana.activated[+] "'region'"
// q = *pp reads x after x = gp; the write through q races with the thread's write through gp.
#include <pthread.h>
#include <stdlib.h>
int *gp;
void *t(void *arg) {
  *gp = 1; // RACE!
  return 0;
}
int main(void) {
  int *h = malloc(sizeof(int));
  gp = h;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  int *x = malloc(sizeof(int));
  int **pp = &x;
  x = gp;
  int *q = *pp;
  *q = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
