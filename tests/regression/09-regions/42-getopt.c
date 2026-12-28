// PARAM: --set ana.activated[+] region
// getopt writes the globals optarg and optind, which are not among its arguments.
#include <goblint.h>
#include <pthread.h>
#include <unistd.h>

int g;

void *t_fun(void *arg) {
  g++; // NORACE
  return NULL;
}

int main(int argc, char **argv) {
  pthread_t id;
  int count = 0;
  pthread_create(&id, NULL, t_fun, NULL);
  while (getopt(argc, argv, "a:b") != -1)
    if (optarg)
      count++;
  __goblint_check(1); // reachable
  pthread_join(id, NULL);
  return count + optind;
}
