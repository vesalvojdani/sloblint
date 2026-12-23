// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster12
// The last unlock of t_fun has no value of g, but must also publish the cluster {g, h}, because h is written.
#define _GNU_SOURCE
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0;
#ifdef __APPLE__
pthread_mutex_t A = PTHREAD_RECURSIVE_MUTEX_INITIALIZER;
#else
pthread_mutex_t A = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
#endif

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  pthread_mutex_lock(&A);
  pthread_mutex_unlock(&A); // forgets g and h, although A is still held
  h = 5;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  int r, s;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&A);
  g = 1;
  h = 1;
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  r = g;
  s = h;
  pthread_mutex_unlock(&A);
  __goblint_check(r == 1);
  __goblint_check(s != 1); // UNKNOWN! (t_fun runs before or after)
  __goblint_check(s != 5); // UNKNOWN! (t_fun runs in between)
  return 0;
}
