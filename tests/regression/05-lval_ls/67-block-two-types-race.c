// An allocated block is used at two struct types. The race is at bytes 8 to 12, which the types place in different members and elements.
#include <pthread.h>
#include <stdlib.h>

struct S { int a; int b; };
struct T { long x; int y; int z; };
void *block;

void *t_fun(void *arg) {
  struct S *s = block;
  s[1].a = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  block = malloc(4 * sizeof(struct T));
  if (block == NULL)
    return 0;
  pthread_create(&id, NULL, t_fun, NULL);
  struct T *t = block;
  t->y = 1; // RACE!
  pthread_join(id, NULL);
  return 0;
}
