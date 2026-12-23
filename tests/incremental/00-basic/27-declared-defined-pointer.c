#include <pthread.h>

int g;
extern void f(void);
void (*fp)(void) = f;

void *t_fun(void *arg) {
  fp(); // unchanged, but f has a body in the new version
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  g = 1; // NORACE
  return 0;
}
