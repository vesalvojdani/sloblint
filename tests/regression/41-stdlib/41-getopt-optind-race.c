// getopt reads and writes the global optind of the C library.
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

char *args[] = {"prog", "-x", "a", "b", 0};

void *t_fun(void *arg) {
  while (getopt(4, args, "x") != -1) {} // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  printf("%d\n", optind); // RACE!
  pthread_join(id, NULL);
  return 0;
}
