// SKIP PARAM: --set ana.activated[+] apron --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster12
// The record of what main has published to A keeps the clusters that main's last critical section does not write.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  g = 4;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  int r;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&A);
  g = 2;
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  h = 1; // publishes the clusters {h} and {g, h}, but not {g}
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  r = g;
  pthread_mutex_unlock(&A);
  __goblint_check(r != 0);
  __goblint_check(r != 2); // UNKNOWN! (t_fun runs before or after)
  __goblint_check(r != 4); // UNKNOWN! (t_fun runs in between)

  pthread_mutex_lock(&A);
  g = 3; // replaces main's record for {g} and {g, h}, and keeps {h}
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  r = g;
  __goblint_check(h == 1);
  pthread_mutex_unlock(&A);
  __goblint_check(r != 2);
  __goblint_check(r != 3); // UNKNOWN! (t_fun runs before or after)
  __goblint_check(r != 4); // UNKNOWN! (t_fun runs in between)
  return 0;
}
