// PARAM: --set ana.activated[+] region --enable ana.race.free
// A thread writes through a pointer to a block that the parent frees: the write and the free race.
#include <pthread.h>
#include <stdlib.h>

void *t_fun(void *arg) {
  int *pointer = arg;
  (*pointer)++; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  int *pointer = malloc(sizeof(*pointer));
  pthread_create(&thread, NULL, t_fun, pointer);
  free(pointer); // RACE!
  pthread_join(thread, NULL);
  return 0;
}
