// PARAM: --set ana.activated[+] region --disable ana.race.free
// Without free-race events, realloc's old-buffer access is represented as a
// read of a pointer value and must still be classified by its pointee region.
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
