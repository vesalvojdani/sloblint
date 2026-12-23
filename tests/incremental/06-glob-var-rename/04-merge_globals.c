#include <pthread.h>

int foo;
int bar;

void *t_foo(void *arg) {
  foo = 1; // NORACE
  return NULL;
}

void *t_bar(void *arg) {
  bar = 1; // NORACE
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, t_foo, NULL);
  pthread_create(&id, NULL, t_bar, NULL);
  return 0;
}
