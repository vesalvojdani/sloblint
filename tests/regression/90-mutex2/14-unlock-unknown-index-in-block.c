// PARAM: --set ana.malloc.unique_address_count 1
// A mutex in an array inside an allocated block is unlocked at an unknown index: it may be the one that is held.
// NOCRASH
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

struct item { int data; pthread_mutex_t m[2]; };
struct item *items;
long may_be_unlocked, held, other_element;

void *t_fun(void *arg) {
  sleep(1);
  pthread_mutex_lock(&items[0].m[1]);
  may_be_unlocked = 1; // RACE!
  held = 1; // NORACE
  pthread_mutex_unlock(&items[0].m[1]);
  pthread_mutex_lock(&items[1].m[0]);
  other_element = 1; // NORACE
  pthread_mutex_unlock(&items[1].m[0]);
  return NULL;
}

int main(int argc, char **argv) {
  pthread_t id;
  int i = argc > 0; // 1
  if (argc > 1000)
    i = 0;
  items = calloc(3, sizeof(struct item));
  if (items == NULL)
    return 0;
  pthread_mutex_init(&items[0].m[0], NULL);
  pthread_mutex_init(&items[0].m[1], NULL);
  pthread_mutex_init(&items[1].m[0], NULL);
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&items[0].m[1]);
  held = 2; // NORACE
  pthread_mutex_unlock(&items[0].m[i]);
  may_be_unlocked = 2; // RACE!

  // The mutex in another element is still held.
  pthread_mutex_lock(&items[0].m[0]);
  pthread_mutex_lock(&items[1].m[0]);
  pthread_mutex_unlock(&items[0].m[0]);
  other_element = 2; // NORACE
  pthread_mutex_unlock(&items[1].m[0]);
  pthread_join(id, NULL);
  return 0;
}
