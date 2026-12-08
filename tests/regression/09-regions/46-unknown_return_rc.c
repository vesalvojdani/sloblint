// PARAM: --set ana.activated[+] region
// An unknown pointer return must overwrite an earlier fresh-region fact.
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
