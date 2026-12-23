// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster12
// The first unlock has no value of g, but must also publish the cluster {g, h}, because h is written.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  __goblint_check(g == 0);
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_mutex_lock(&A);
  pthread_create(&id, NULL, t_fun, NULL); // publishes the globals as initial values and forgets them
  h = 5;
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  __goblint_check(g == 0);
  __goblint_check(h == 5);
  g = 0;
  pthread_mutex_unlock(&A);
  return 0;
}
