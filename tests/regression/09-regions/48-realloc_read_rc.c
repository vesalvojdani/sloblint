// PARAM: --set ana.activated[+] region --disable ana.race.free
// A thread writes through a pointer to a block that the parent passes to realloc: the write and the
// realloc race (race on free is off, so realloc is seen as a read of the old block).
#include <pthread.h>
#include <stdlib.h>

void *t_fun(void *arg) {
  int *pointer = arg;
  *pointer = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  int *pointer = malloc(sizeof(*pointer));
  pthread_create(&thread, NULL, t_fun, pointer);
  realloc(pointer, sizeof(*pointer)); // RACE!
  pthread_join(thread, NULL);
  return 0;
}
