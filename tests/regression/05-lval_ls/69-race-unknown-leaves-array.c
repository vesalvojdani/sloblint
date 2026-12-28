// PARAM: --enable ana.race.direct-arithmetic --enable ana.race.different-types
// Through a pointer with an unknown target: arithmetic that leaves an array field, and records with flexible array members.
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct S { int before; int array[4]; int after; };
struct S from_array, behind;
struct record { int length; char data[]; };
uintptr_t h1, h2, h4;

void *t_fun(void *arg) {
  struct S *p = (struct S *)(h1 ^ 0x5a5aUL);
  memset((char *)p->array - offsetof(struct S, array), 0, sizeof(struct S)); // RACE!
  struct S *q = (struct S *)(h2 ^ 0x5a5aUL);
  *(int *)((char *)q->array + sizeof(q->array)) = 1; // RACE!
  struct record *r = (struct record *)(h4 ^ 0x5a5aUL);
  r->data[4] = 1; // RACE!
  return NULL;
}

int main(void) {
  h1 = (uintptr_t)&from_array ^ 0x5a5aUL;
  h2 = (uintptr_t)&behind ^ 0x5a5aUL;
  char *block = malloc(64);
  if (!block)
    return 1;
  h4 = (uintptr_t)block ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  from_array.before = 1; // RACE!
  behind.after = 1; // RACE!
  struct record *second = (struct record *)((h4 ^ 0x5a5aUL) + 8);
  second->length = 1; // RACE!
  pthread_join(id, NULL);
  return 0;
}
