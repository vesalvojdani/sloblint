#include <pthread.h> // CRAM
#include <stdint.h>

struct S {
  int field;
};

int arr[2];
struct S s;
uintptr_t gi;

void *t_fun(void *arg) {
  int *p = (int *)(gi ^ 0x5a5aUL); // pointer to unknown target
  *(p + 1) = 1; // access of arithmetic type is dropped unless ana.race.direct-arithmetic is enabled
  struct S *q = (struct S *)(gi ^ 0x5a5aUL);
  q->field = 1; // access to a field is collected
  return NULL;
}

int main(void) {
  gi = (uintptr_t)arr ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  arr[1] = 5;
  s.field = 5;
  pthread_join(id, NULL);
  return 0;
}
