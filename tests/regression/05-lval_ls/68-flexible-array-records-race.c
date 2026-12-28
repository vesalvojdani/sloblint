// Records with flexible array members, one after the other in one block.
#include <pthread.h>
#include <stdlib.h>

struct record { int length; char data[]; };
char *block, *single;

void *t_fun(void *arg) {
  struct record *first = (struct record *)block;
  first->data[4] = 1; // RACE!
  ((struct record *)single)->data[4] = 1; // NORACE
  return NULL;
}

int main(void) {
  block = malloc(64);
  single = malloc(64);
  if (!block || !single)
    return 1;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  struct record *second = (struct record *)(block + 8);
  second->length = 1; // RACE!
  ((struct record *)single)->length = 1; // NORACE
  pthread_join(id, NULL);
  return 0;
}
