// PARAM: --set ana.activated[+] region
// A pointer field of a fresh block is overwritten with an unknown value in both threads and then
// dereferenced: the unknown pointee is shared, so the writes race.
#include <pthread.h>
#include <stdlib.h>

extern void __goblint_unknown(void *); // shallow write

struct inner {
  int value;
};

struct outer {
  struct inner *pointer;
};

static struct inner *load_pointer(struct outer *outer) {
  return outer->pointer;
}

void *t_fun(void *arg) {
  struct outer *outer = malloc(sizeof(*outer));
  __goblint_unknown(&outer->pointer);
  struct inner *inner = load_pointer(outer);
  inner->value = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, t_fun, NULL);

  struct outer *outer = malloc(sizeof(*outer));
  __goblint_unknown(&outer->pointer);
  struct inner *inner = outer->pointer;
  inner->value = 2; // RACE!
  pthread_join(thread, NULL);
  return 0;
}
