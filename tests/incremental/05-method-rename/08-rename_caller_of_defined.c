#include <pthread.h>

int g;
extern void f(void);

void foo(void) {
  f();
}

void write_g(void) {
  foo();
  g = 2; // RACE!
}

void *t_fun(void *arg) {
  write_g();
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  g = 1; // RACE!
  return 0;
}
