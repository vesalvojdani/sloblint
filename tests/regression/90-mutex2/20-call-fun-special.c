// The function pointer is read although it only points to a library function.
#include <pthread.h>
#include <stdlib.h>

void (*fp)(void *) = free;

void *t_fun(void *arg) {
  fp = free; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  fp(NULL); // RACE!
  return 0;
}
