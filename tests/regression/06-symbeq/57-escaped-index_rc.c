// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The index of the per-element lock is a local whose address escapes to
// another thread before the lock, and that thread changes it between the lock
// and the access.
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[4];
pthread_mutex_t m[4];

void *t(void *arg) {
  int j = __VERIFIER_nondet_int();
  if (0 <= j && j < 4) {
    pthread_mutex_lock(&m[j]);
    a[j]++; // RACE!
    pthread_mutex_unlock(&m[j]);
  }
  return NULL;
}

void *setter(void *arg) {
  int *ip = arg;
  *ip = __VERIFIER_nondet_int() & 3; // RACE!
  return NULL;
}

int main() {
  for (int k = 0; k < 4; k++)
    pthread_mutex_init(&m[k], NULL);
  int i = __VERIFIER_nondet_int() & 3;
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t, NULL);
  pthread_create(&id2, NULL, setter, &i);
  pthread_mutex_lock(&m[i]); // RACE!
  a[i]++; // RACE!
  return 0;
}
