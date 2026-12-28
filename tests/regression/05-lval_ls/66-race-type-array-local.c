// An access through a pointer with an unknown target against a copy of a whole struct, in an array and in a local variable.
#include <pthread.h>
#include <stdint.h>

struct S { int f; int g; };
struct S array[2];
struct T { int h; int k; };
struct T source;
uintptr_t in_array, in_local;

void *t_fun(void *arg) {
  struct S *p = (struct S *)(in_array ^ 0x5a5aUL);
  p->g = 1; // RACE!
  struct T *q = (struct T *)(in_local ^ 0x5a5aUL);
  q->k = 1; // RACE!
  return NULL;
}

int main(void) {
  struct T local = {0, 0};
  struct S other = {0, 0};
  in_array = (uintptr_t)&array[1] ^ 0x5a5aUL;
  in_local = (uintptr_t)&local ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  array[1] = other; // RACE!
  local = source; // RACE!
  pthread_join(id, NULL);
  return 0;
}
