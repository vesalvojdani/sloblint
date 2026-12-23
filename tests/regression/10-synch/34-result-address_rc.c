#include <pthread.h>

int a, b;

void *ret_fun(void *arg) {
  return &b;
}

void *t_fun(void *arg) {
  a = 1; // RACE!
  b = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id, id2;
  int *p = &a;
  pthread_create(&id, NULL, ret_fun, NULL);
  pthread_create(&id2, NULL, t_fun, NULL);

  *p = pthread_join(id, (void **)&p); // RACE! (GCC evaluates the address before the call, Clang after it)

  pthread_join(id2, NULL);
  return 0;
}
