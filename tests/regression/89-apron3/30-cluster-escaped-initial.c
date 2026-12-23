// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster12
// x escapes after the initial values are published, so its value from before the escape is not published to A.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *nothing(void *arg) {
  return NULL;
}

void *t_fun(void *arg) {
  int *p = arg;
  pthread_mutex_lock(&A);
  *p = 2;
  g = 2;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id, id2;
  int r, s;
  int x = 0;
  pthread_create(&id, NULL, nothing, NULL);

  pthread_mutex_lock(&A);
  h = 1; // before x escapes
  pthread_mutex_unlock(&A);
  pthread_create(&id2, NULL, t_fun, &x); // x escapes

  pthread_mutex_lock(&A);
  r = x;
  s = g;
  pthread_mutex_unlock(&A);
  __goblint_check(r != 0); // UNKNOWN! (main runs first)
  __goblint_check(r != 2); // UNKNOWN! (t_fun runs first)
  __goblint_check(s != 0); // UNKNOWN! (main runs first)
  __goblint_check(s != 2); // UNKNOWN! (t_fun runs first)
  __goblint_check(s <= 2);
  pthread_mutex_lock(&A);
  __goblint_check(h == 1);
  pthread_mutex_unlock(&A);
  pthread_join(id2, NULL); // x must live as long as t_fun
  return 0;
}
