// PARAM: --set ana.base.privatization mine-nothread
// The critical sections of t_fun overlap: it locks A after writing g with B held, and unlocks A last.
#include <pthread.h>
#include <goblint.h>

int g = 0;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&B);
  g = 2;
  pthread_mutex_lock(&A);
  pthread_mutex_unlock(&B); // main locks A first, so it cannot lock B before A is unlocked
  pthread_mutex_unlock(&A); // must publish g
  return NULL;
}

int main(void) {
  pthread_t id;
  int r;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&A);
  pthread_mutex_lock(&B);
  r = g;
  pthread_mutex_unlock(&B);
  pthread_mutex_unlock(&A);
  __goblint_check(r != 0); // UNKNOWN! (main runs first)
  __goblint_check(r != 2); // UNKNOWN! (t_fun runs first)
  return 0;
}
