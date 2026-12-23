// getopt reorders the elements of argv, such that the operands come last.
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

char *args[] = {"prog", "a", "-x", "b", 0};

void *t_fun(void *arg) {
  while (getopt(4, args, "x") != -1) {} // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  puts(args[1]); // RACE!
  pthread_join(id, NULL);
  return 0;
}
