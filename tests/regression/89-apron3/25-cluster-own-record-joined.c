// SKIP PARAM: --set ana.activated[+] apron --set ana.activated[+] threadJoins --set ana.path_sens[+] threadflag --set ana.relation.privatization mutex-meet-tid-cluster-power
// Like 24-cluster-own-record, but main takes over the record of the joined thread t_fun.
#include <pthread.h>
#include <goblint.h>

int g = 0, h = 0, i = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  g = 2;
  h = 2;
  pthread_mutex_unlock(&A);

  pthread_mutex_lock(&A);
  i = 1; // publishes the clusters that contain i, but not {g}, {h} and {g, h}
  pthread_mutex_unlock(&A);
  return NULL;
}

void *t_fun2(void *arg) {
  pthread_mutex_lock(&A);
  g = 4;
  h = 4;
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id, id2;
  int r, s;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_create(&id2, NULL, t_fun2, NULL);
  pthread_join(id, NULL);

  pthread_mutex_lock(&A);
  r = g;
  s = h;
  pthread_mutex_unlock(&A);
  __goblint_check(r == s);
  __goblint_check(r != 0);
  __goblint_check(r != 2); // UNKNOWN! (t_fun2 runs before t_fun)
  __goblint_check(r != 4); // UNKNOWN! (t_fun2 runs between the first critical section of t_fun and the one of main)
  return 0;
}
