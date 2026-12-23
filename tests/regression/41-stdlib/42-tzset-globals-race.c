// localtime_r may set the global timezone of the C library.
#include <pthread.h>
#include <stdio.h>
#include <time.h>

void *t_fun(void *arg) {
  time_t t = 0;
  struct tm tm;
  localtime_r(&t, &tm); // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  printf("%ld\n", timezone); // RACE!
  pthread_join(id, NULL);
  return 0;
}
