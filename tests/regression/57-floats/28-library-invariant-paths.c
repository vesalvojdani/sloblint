// PARAM: --enable ana.float.interval --set ana.activated[+] tmpSpecial --enable ana.sv-comp.functions
// The result of a math function is used to refine its argument only if the variable holds it on all paths,
// in this activation of the function, and no other thread can change either.
#include <goblint.h>
#include <math.h>
#include <pthread.h>
extern int __VERIFIER_nondet_int();

double g = 7.0;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void one_path(double x) {
  int r;
  if (__VERIFIER_nondet_int())
    r = isgreater(x, 5.0);
  else
    r = 1;
  if (r)
    __goblint_check(1); // reachable
}

int recursive(int n, double x) {
  int r;
  if (n) {
    r = 1;
    recursive(0, 0.5);
    if (r)
      __goblint_check(x < 5.0);
    return 0;
  }
  r = isnan(x);
  return r;
}

void all_paths(double x) {
  int r;
  if (__VERIFIER_nondet_int())
    r = isgreater(x, 5.0);
  else
    r = isgreater(x, 5.0);
  if (r)
    __goblint_check(x >= 5.0);
}

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  g = 1.0;
  pthread_mutex_unlock(&m);
  return NULL;
}

int main() {
  one_path(2.0);
  recursive(1, 2.0);
  all_paths(__VERIFIER_nondet_int());

  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&m);
  int r = isgreater(g, 5.0);
  pthread_mutex_unlock(&m);
  pthread_join(id, NULL);
  pthread_mutex_lock(&m);
  if (r)
    __goblint_check(g > 5.0); // UNKNOWN!
  pthread_mutex_unlock(&m);
  return 0;
}
