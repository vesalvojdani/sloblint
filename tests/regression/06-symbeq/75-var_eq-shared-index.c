// PARAM: --set ana.activated[+] var_eq
// This or another thread may change a global index or pointer after it has been used to compute an address.
#include <pthread.h>
#include <stdlib.h>
#include <goblint.h>

struct s {
  int f;
};

int i; // protected by m
struct s s1, s2;
struct s *p = &s1; // protected by m
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  i = 1;
  p = &s2;
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  int a[2];
  a[0] = rand();
  a[1] = rand();

  i = rand() % 2;
  int *q = &a[i];
  i = rand() % 2;
  __goblint_check(q == &a[i]); // UNKNOWN!
  i = 0;

  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&m);
  int x = a[i];
  q = &a[i];
  int *r = &p->f;
  pthread_mutex_unlock(&m);
  pthread_mutex_lock(&m);
  __goblint_check(x == a[i]); // UNKNOWN!
  __goblint_check(q == &a[i]); // UNKNOWN!
  __goblint_check(r == &p->f); // UNKNOWN!
  if (q != &a[i])
    __goblint_check(1); // reachable
  pthread_mutex_unlock(&m);

  int j = rand() % 2;
  x = a[j];
  __goblint_check(x == a[j]);
  struct s *l = rand() ? &s1 : &s2;
  r = &l->f;
  __goblint_check(r == &l->f);
  return 0;
}
