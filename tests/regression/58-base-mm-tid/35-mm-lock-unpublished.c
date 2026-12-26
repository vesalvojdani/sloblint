// PARAM: --set ana.path_sens[+] threadflag --set ana.base.privatization mutex-meet
// NOCRASH: x escapes in one branch only, so its value 5 from the other branch is only in the local state when A is locked. Its meet with the published value 0 was bottom.
#include <pthread.h>
#include <goblint.h>

int *p;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  return NULL;
}

int main(void) {
  int r; // any value
  int x = 0;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  if (r)
    p = &x;
  else
    x = 5;
  pthread_mutex_lock(&A);
  __goblint_check(x == 0); // UNKNOWN!
  __goblint_check(x == 5); // UNKNOWN!
  pthread_mutex_unlock(&A);
  return 0;
}
