// The arguments are read although it is not known which function is called.
#include <pthread.h>

extern void *dlsym(void *handle, const char *name);

int g;

void *t_fun(void *arg) {
  g = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  void (*fp)(int) = (void (*)(int)) dlsym(NULL, "f");
  pthread_create(&id, NULL, t_fun, NULL);
  fp(g); // RACE!
  return 0;
}
