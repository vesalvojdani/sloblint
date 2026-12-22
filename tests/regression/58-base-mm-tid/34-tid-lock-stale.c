// PARAM: --set ana.path_sens[+] threadflag --set ana.base.privatization mutex-meet-tid
// Same as t_loop in 13-privatized/99-mm-lock-stale, but with mutex-meet-tid.
#include <pthread.h>
#include <goblint.h>

int g; // only accessed with A held
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&B);
  for (int i = 0; i < 2; i++) {} // widening point
  pthread_mutex_lock(&A);
  __goblint_check(g == 0); // UNKNOWN!
  __goblint_check(g == 1); // UNKNOWN!
  pthread_mutex_unlock(&A);
  pthread_mutex_unlock(&B);
  return NULL;
}

int main(void) {
  int r; // any value
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&A);
  g = r;
  pthread_mutex_unlock(&A);
  return 0;
}
