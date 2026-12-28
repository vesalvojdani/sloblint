// PARAM: --set ana.activated[+] var_eq --set ana.activated[-] expRelation
// Same as 47-atomic/08-reread, but for var_eq.
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <goblint.h>

atomic_int x;
int a[2];

void *t_fun(void *arg) {
  while (1)
    x = !x;
  return NULL;
}

int main(void) {
  a[0] = rand();
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  __goblint_check(x == x); // UNKNOWN!
  __goblint_check(a[x] == a[x]); // UNKNOWN!
  if (x != x)
    __goblint_check(1); // reachable

  // reads in different statements
  int *p = &a[x];
  int *q = &a[x];
  __goblint_check(p == q); // UNKNOWN!
  if (p != q)
    __goblint_check(1); // reachable

  int r = x;
  int s = r;
  __goblint_check(r == r);
  __goblint_check(r == s);
  __goblint_check(a[r] == a[r]);
  return 0;
}
