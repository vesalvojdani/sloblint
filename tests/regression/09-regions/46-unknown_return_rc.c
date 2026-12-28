// PARAM: --set ana.activated[+] region
// A pointer to a fresh block is overwritten by the result of an unknown function in both threads
// before the write: the writes go to an unknown shared object and race.
#include <pthread.h>
#include <stdlib.h>

struct inner {
  int value;
};

extern struct inner *unknown_pointer(void);

void *t_fun(void *arg) {
  struct inner *pointer = malloc(sizeof(*pointer));
  pointer = unknown_pointer();
  pointer->value = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, t_fun, NULL);

  struct inner *pointer = malloc(sizeof(*pointer));
  pointer = unknown_pointer();
  pointer->value = 2; // RACE!
  pthread_join(thread, NULL);
  return 0;
}
