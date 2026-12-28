// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The result of a locking function is assigned to the index of a held lock.
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[4], b[4];
pthread_mutex_t m[4], other;

void *t_fun(void *arg) {
  int j = __VERIFIER_nondet_int() & 3;
  pthread_mutex_lock(&m[j]);
  a[j]++; // RACE!
  b[j]++; // RACE!
  pthread_mutex_unlock(&m[j]);
  return NULL;
}

int main() {
  for (int k = 0; k < 4; k++)
    pthread_mutex_init(&m[k], NULL);
  pthread_mutex_init(&other, NULL);

  int i1 = __VERIFIER_nondet_int() & 3, k1 = i1;
  int i2 = __VERIFIER_nondet_int() & 3, k2 = i2;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  i1 = pthread_mutex_lock(&m[i1]); // i1 = 0, but m[k1] is held
  a[i1]++; // RACE!
  pthread_mutex_unlock(&m[k1]);

  pthread_mutex_lock(&other);
  pthread_mutex_lock(&m[i2]);
  i2 = pthread_mutex_unlock(&other); // i2 = 0, but m[k2] is held
  b[i2]++; // RACE!
  pthread_mutex_unlock(&m[k2]);
  return 0;
}
