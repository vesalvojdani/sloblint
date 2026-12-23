#include <pthread.h>

int g;

void *t_fun(void *arg) {
  int l;
  g = 1; // RACE!
  l = 2;
  g = l; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  g = 3; // RACE!
  return 0;
}
