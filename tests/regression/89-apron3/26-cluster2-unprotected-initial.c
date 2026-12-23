// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster2
// The initial value of h is only published in the cluster {g, h}, and g is not protected by A.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  g = 1;
  pthread_mutex_lock(&A);
  h = 2;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  int r;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&A);
  r = h;
  pthread_mutex_unlock(&A);
  __goblint_check(r >= 0);
  __goblint_check(r <= 2);
  __goblint_check(r != 0); // UNKNOWN! (main runs first)
  __goblint_check(r != 2); // UNKNOWN! (t_fun runs first)
  return 0;
}
