// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The per-element lock m[i] is taken in one activation of f and the access
// a[i] happens in a recursive activation, where i has another value: a[1] is
// accessed while only m[0] is held.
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

void f(int i, int depth) {
  if (depth == 0) {
    pthread_mutex_lock(&m[i]);
    f(i + 1, 1);
    pthread_mutex_unlock(&m[i]);
  } else {
    a[i]++; // RACE!
  }
}

int main() {
  for (int k = 0; k < 4; k++)
    pthread_mutex_init(&m[k], NULL);
  int i = __VERIFIER_nondet_int() & 1;
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  f(i, 0);
  return 0;
}
