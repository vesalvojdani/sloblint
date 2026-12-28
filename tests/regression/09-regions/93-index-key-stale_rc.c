// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
// arr[i] holds gp and arr[i + 1] a fresh block; after i++ and i-- the pointer read from
// arr[i] points to gp's block, so the write through it races with the thread's write.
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
  int i = 0;
  arr[i] = gp;
  i++;
  arr[i] = malloc(sizeof(int));
  i--;
  int *x = arr[i];
  *x = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
