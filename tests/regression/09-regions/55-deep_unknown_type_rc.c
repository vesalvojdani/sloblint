// PARAM: --set ana.activated[+] region
// A deep access rooted at a local aggregate may reach an unknown object of a
// known composite type. With no concrete shared target in this test, the race
// depends on preserving the type-based access whose var_opt is None.
#include <pthread.h>

struct payload {
  int value;
};

struct holder {
  struct payload *pointer;
};

extern struct payload *unknown_payload(void);
extern void unknown_write(struct holder *holder);

static void *worker(void *arg) {
  struct holder local;
  local.pointer = unknown_payload();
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
