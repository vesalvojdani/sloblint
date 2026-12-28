// SKIP PARAM: --set ana.activated[+] apron --set ana.activated[-] expRelation
// Same as 47-atomic/08-reread, but for the relational analysis, which reads globals into temporary variables.
#include <pthread.h>
#include <stdatomic.h>
#include <goblint.h>

atomic_int x;
atomic_int y; // protected by m
int g; // protected by m
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  while (1) {
    x = !x;
    pthread_mutex_lock(&m);
    y = !y;
    g = !g;
    pthread_mutex_unlock(&m);
  }
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  __goblint_check(x == x); // UNKNOWN!
  int d = x - x;
  __goblint_check(d == 0); // UNKNOWN!
  if (x != x)
    __goblint_check(1); // reachable

  pthread_mutex_lock(&m);
  __goblint_check(y == y);
  d = y - y;
  __goblint_check(d == 0);
  d = g - g;
  __goblint_check(d == 0);
  pthread_mutex_unlock(&m);
  return 0;
}
