// PARAM: --set ana.base.privatization mutex-meet --set ana.path_sens[+] threadflag
// When A is locked, the local state may have a stale value of g, which must not refine the value published for A.
#include <pthread.h>
#include <goblint.h>

int g; // only accessed with A held
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;

// Created while A is held, so it starts with the value that g has there.
void *t_create(void *arg) {
  pthread_mutex_lock(&A);
  __goblint_check(g == 1); // UNKNOWN!
  pthread_mutex_unlock(&A);
  return NULL;
}

// Before the writes in main are known, B seems to protect g as well. So g gets its initial value when B is locked, and this value survives widening.
void *t_loop(void *arg) {
  pthread_mutex_lock(&B);
  for (int i = 0; i < 2; i++) {}
  pthread_mutex_lock(&A);
  __goblint_check(g == 0); // UNKNOWN!
  __goblint_check(g == 1); // UNKNOWN!
  pthread_mutex_unlock(&A);
  pthread_mutex_unlock(&B);
  return NULL;
}

int main(void) {
  int r; // any value
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t_loop, NULL);
  pthread_mutex_lock(&A);
  g = 1;
  pthread_create(&id2, NULL, t_create, NULL);
  g = r;
  pthread_mutex_unlock(&A);
  return 0;
}
