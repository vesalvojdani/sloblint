// PARAM: --set ana.activated[+] var_eq
#include <goblint.h>
#include <pthread.h>

void *t_fun(void *arg) {
  return NULL;
}

int main(void) {
  pthread_t id = 0;
  pthread_t old = id;
  pthread_t copy = old;
  __goblint_check(id == old);
  pthread_create(&id, NULL, t_fun, NULL);
  __goblint_check(id == old); // UNKNOWN!
  __goblint_check(copy == old);
  pthread_join(id, NULL);
  return 0;
}
