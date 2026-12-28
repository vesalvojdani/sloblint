// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// Twin of 60: each activation of f accesses a[i] only under its own lock m[i],
// also while a lock of the calling activation is held.
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[4];
pthread_mutex_t m[4];

void *t(void *arg) {
  int j = __VERIFIER_nondet_int();
  if (0 <= j && j < 4) {
    pthread_mutex_lock(&m[j]);
    a[j]++; // NORACE
    pthread_mutex_unlock(&m[j]);
  }
  return NULL;
}

void f(int i, int depth) {
  pthread_mutex_lock(&m[i]);
  a[i]++; // NORACE
  if (depth == 0)
    f(i + 1, 1);
  pthread_mutex_unlock(&m[i]);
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
