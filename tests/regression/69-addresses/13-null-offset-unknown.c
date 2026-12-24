// PARAM: --enable ana.race.direct-arithmetic
// NULL plus an integer may be the address of any object, unless the integer is known to be small.
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>

struct s {
  int a;
  int arr[4];
  char large[1 << 23];
  int last;
};

int g, h, i;
int *q; // NULL or &i

void *address_fun(void *arg) {
  char *c = (char *)q;
  c += (uintptr_t)&g;
  if (q == NULL)
    *(int *)c = 1; // RACE!
  return NULL;
}

void *index_fun(void *arg) {
  struct s *s = NULL;
  int *r = &s->arr[((uintptr_t)&h - offsetof(struct s, arr)) / sizeof(int)];
  *r = 1; // RACE!
  return NULL;
}

void *steps_fun(void *arg) {
  char *c = NULL;
  while (c < (char *)&i)
    c += sizeof(int);
  *(int *)c = 1; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, address_fun, NULL);
  pthread_create(&id, NULL, index_fun, NULL);
  pthread_create(&id, NULL, steps_fun, NULL);
  g = 2; // RACE!
  h = 2; // RACE!
  i = 2; // RACE!
  return 0;
}
