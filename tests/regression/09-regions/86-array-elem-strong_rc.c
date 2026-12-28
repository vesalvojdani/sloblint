// PARAM: --set ana.activated[+] "'region'"
// arr[0] holds gp and arr[1] a fresh block; x = arr[0] points to gp's block, so the write
// through x races with the thread's write.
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
  int *arr[2];
  arr[0] = gp;
  arr[1] = malloc(sizeof(int));
  int *x = arr[0];
  *x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
