// The offset is the address of g, so null plus the offset is g and not a null pointer.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>

struct s {
  int first;
  int second;
} g;

char buf[8];
int r; // rand

void *t_fun(void *arg) {
  char *base = r ? buf : NULL;
  ((struct s *)(base + (uintptr_t)&g))->second = 1; // RACE
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  g.second = 2; // RACE
  pthread_join(id, NULL);
  return 0;
}
