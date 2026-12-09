// PARAM: --set ana.activated[+] region
// A thread copies a pointer declared extern (value unknown) into a local and writes through it,
// while main writes a global of the same type: the writes race.
#include <pthread.h>

struct payload {
  int value;
};

extern struct payload *external_pointer;
struct payload shared;

static void *worker(void *arg) {
  struct payload *local = external_pointer;
  local->value = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, worker, NULL);
  shared.value = 2; // RACE!
  pthread_join(thread, NULL);
  return 0;
}
