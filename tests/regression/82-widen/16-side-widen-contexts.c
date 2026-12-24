// PARAM: --enable ana.int.interval
// NOTIMEOUT: h has a new context for each value of g and increases g in each of them.
#include <pthread.h>

int g;

void h(int v) {
  g = v + 1;
}

void *t_fun(void *arg) {
  h(g);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  h(g);
  return 0;
}
