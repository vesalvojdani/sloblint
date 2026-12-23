// Another thread may write an atomic object between two reads in one expression without a data race.
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <goblint.h>

struct s {
  atomic_int f;
};

atomic_int x;
atomic_int *p = &x;
struct s s;
int a[2];
int g;

void *t_fun(void *arg) {
  while (1) {
    x = !x;
    s.f = !s.f;
  }
  return NULL;
}

int main(void) {
  g = rand() % 2;
  a[0] = rand();
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  __goblint_check(x == x); // UNKNOWN!
  __goblint_check(x - x == 0); // UNKNOWN!
  __goblint_check(x <= x); // UNKNOWN!
  __goblint_check(-x == -x); // UNKNOWN!
  __goblint_check(*p == *p); // UNKNOWN!
  __goblint_check(s.f == s.f); // UNKNOWN!
  __goblint_check(a[x] == a[x]); // UNKNOWN!
  __goblint_check(&a[x] == &a[x]); // UNKNOWN!
  if (x != x)
    __goblint_check(1); // reachable

  int r = x;
  __goblint_check(r == r);
  __goblint_check(&x == &x); // no read
  __goblint_check(g == g); // not atomic: may only differ if there is a data race
  __goblint_check(a[g] == a[g]);
  return 0;
}
