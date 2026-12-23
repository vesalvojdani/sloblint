// Functions that set the global timezone do not race with each other.
#include <pthread.h>
#include <stdio.h>
#include <time.h>

void *t_fun(void *arg) {
  time_t t = 0;
  struct tm tm;
  localtime_r(&t, &tm); // NORACE
  return NULL;
}

int main(void) {
  pthread_t id;
  struct tm tm = {.tm_year = 100, .tm_mday = 1};
  tzset();
  printf("%ld\n", timezone); // NORACE
  pthread_create(&id, NULL, t_fun, NULL);
  mktime(&tm); // NORACE
  pthread_join(id, NULL);
  return 0;
}
