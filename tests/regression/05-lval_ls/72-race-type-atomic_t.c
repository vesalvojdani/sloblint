// Plain accesses of the counter of an atomic_t through pointers with unknown targets are recorded for this structure.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

typedef struct { int counter; } atomic_t;
uintptr_t hidden;

void *t_fun(void *arg) {
  atomic_t *v = (atomic_t *)(hidden ^ 0x5a5aUL);
  v->counter++; // RACE!
  return NULL;
}

int main(void) {
  atomic_t *block = malloc(sizeof(atomic_t));
  if (!block)
    return 1;
  hidden = (uintptr_t)block ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  atomic_t *v = (atomic_t *)(hidden ^ 0x5a5aUL);
  v->counter++; // RACE!
  pthread_join(id, NULL);
  return 0;
}
