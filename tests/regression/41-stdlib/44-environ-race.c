// localtime_r searches the environment for TZ, while setenv changes the global environ of the C library.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

void *t_fun(void *arg) {
  time_t t = 0;
  struct tm tm;
  localtime_r(&t, &tm); // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  puts(environ[0]); // NORACE
  pthread_create(&id, NULL, t_fun, NULL);
  setenv("NAME", "value", 1); // RACE!
  pthread_join(id, NULL);
  return 0;
}
