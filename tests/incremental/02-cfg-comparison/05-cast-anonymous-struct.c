#include <pthread.h>
#include <stdlib.h>

typedef struct { int a; } S; // only occurs in casts
void *p;

void set(void) {
  ((S *) p)->a = 1;
}

void *t_fun(void *arg) {
  ((S *) p)->a = 2; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  p = malloc(sizeof(int));
  set();
  pthread_create(&id, NULL, t_fun, NULL);
  ((S *) p)->a = 3; // RACE!
  return 0;
}
