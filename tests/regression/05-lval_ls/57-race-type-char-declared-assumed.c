// CRAM
// Without ana.race.different-types, a type-based access through a char pointer is assumed not to reach a variable of another type, and the assumption is declared.
#include <pthread.h>
#include <stdint.h>
struct T { int h; int k; };
struct T gt;
uintptr_t gi;
void *t(void *arg) {
  char *p = (char *)(gi ^ 0x5a5aUL);
  *p = 1;
  return NULL;
}
int main(void) {
  gi = (uintptr_t)&gt.k ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  gt.k = 5;
  pthread_join(id, NULL);
  return 0;
}
