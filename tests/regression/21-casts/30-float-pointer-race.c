// Two threads write an object through a pointer that was cast to a pointer to a floating-point type.
#include <pthread.h>
#include <stdlib.h>

struct ints { long on; long data; } s;
struct floats { double f; long z; } t;
double *allocated;

void *t_fun(void *arg) {
  *(double *) &s.on = 1.0; // RACE!
  s.data = 1; // NORACE
  *(double *) &t = 1.0; // RACE!
  allocated[0] = 1.0; // RACE!
  return NULL;
}

int main(void) {
  allocated = malloc(sizeof(double));
  if (allocated == NULL)
    return 0;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  s.on = 2; // RACE!
  t.f = 2.0; // RACE!
  allocated[0] = 2.0; // RACE!
  pthread_join(id, NULL);
  return 0;
}
