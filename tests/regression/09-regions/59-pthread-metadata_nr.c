// PARAM: --set ana.activated[+] region
// Opaque synchronization metadata writes must not poison the fresh region of
// the enclosing application object.
#include <pthread.h>
#include <stdlib.h>

struct item {
  pthread_cond_t condition;
  int value;
};

static void *worker(void *arg) {
  struct item *item = malloc(sizeof(*item));
  pthread_cond_init(&item->condition, NULL);
  item->value++; // NORACE
  return NULL;
}

int main(void) {
  pthread_t threads[2];
  for (int i = 0; i < 2; i++)
    pthread_create(&threads[i], NULL, worker, NULL);
  for (int i = 0; i < 2; i++)
    pthread_join(threads[i], NULL);
  return 0;
}
