// PARAM: --set ana.activated[+] "'region'"
// A pointer first bound to fresh memory is reassigned to a global array (array decay); the write through it races with the thread writing the array.
#include <pthread.h>
#include <stdlib.h>
int g_arr[4];
void *t(void *arg) {
  g_arr[0] = 1; // RACE!
  return 0;
}
int main(void) {
  void *p = malloc(sizeof(int));
  if (!p) return 1;
  p = g_arr;
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  *(int *)p = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
