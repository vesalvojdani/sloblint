// PARAM: --set ana.activated[+] region
// A pointer global with no definition in this translation unit has an unknown
// value. Copying it into a local must not turn its extern declaration into a
// precise shared-region owner and hide the unknown pointee race.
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
