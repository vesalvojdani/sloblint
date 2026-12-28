// PARAM: --set ana.activated[+] "'var_eq'"
#include <pthread.h>
#include <goblint.h>

void *t_fun(void *arg) {
  return NULL;
}

int main(int argc, char **argv) {
  pthread_t id;
  int r = pthread_create(&id, NULL, t_fun, NULL);
  __goblint_check(argc == r); // UNKNOWN!
  return 0;
}
