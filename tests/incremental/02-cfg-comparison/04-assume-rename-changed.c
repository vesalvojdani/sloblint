#include <pthread.h>

int f, g, h;

void *t_fun(void *arg) {
  f = 1;
  if (arg == NULL)
    h = 1;
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  g = 2; // NORACE
  return 0;
}
