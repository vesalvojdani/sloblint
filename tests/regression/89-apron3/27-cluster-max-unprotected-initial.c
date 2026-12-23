// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster-max
// The initial values of h and i are only published in the cluster {g, h, i}, and g is not protected by A.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0, i = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  g = 1;
  pthread_mutex_lock(&A);
  h = 2;
  i = 2;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  int r, s;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&A);
  r = h;
  s = i;
  pthread_mutex_unlock(&A);
  __goblint_check(r == s);
  __goblint_check(r != 0); // UNKNOWN! (main runs first)
  __goblint_check(r != 2); // UNKNOWN! (t_fun runs first)
  return 0;
}
