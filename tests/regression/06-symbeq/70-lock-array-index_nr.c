// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --enable ana.sv-comp.functions
// The index of the held lock is in another array element than the one that changes.
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

void *t_fun(void *arg) {
  int j = 0;
  pthread_mutex_lock(&m[j]);
  a[j]++; // NORACE
  pthread_mutex_unlock(&m[j]);
  return NULL;
}

int main(void) {
  int idx[2];
  int i = __VERIFIER_nondet_int() & 3; // any index
  idx[0] = idx[1] = i;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&m[idx[0]]);
  idx[1] = 0;
  a[idx[0]]++; // NORACE
  pthread_mutex_unlock(&m[idx[0]]);
  pthread_join(id, NULL);
  return 0;
}
