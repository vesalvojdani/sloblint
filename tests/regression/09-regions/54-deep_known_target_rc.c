// PARAM: --set ana.activated[+] region
// A deep access rooted at a local aggregate must still use its concrete
// reachable global target. There is no unknown pointer/type alternative in
// this test, so the race depends on the Fresh-root-to-target fallback.
#include <pthread.h>

struct holder {
  int *pointer;
};

int shared;

extern void unknown_write(struct holder *holder);

static void *worker(void *arg) {
  struct holder local;
  local.pointer = &shared;
  unknown_write(&local); // RACE!
  return NULL;
}

int main(void) {
  pthread_t first, second;
  pthread_create(&first, NULL, worker, NULL);
  pthread_create(&second, NULL, worker, NULL);
  pthread_join(first, NULL);
  pthread_join(second, NULL);
  return 0;
}
