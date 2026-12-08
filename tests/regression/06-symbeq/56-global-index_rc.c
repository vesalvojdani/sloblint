// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The index of the per-element lock is a global that another thread changes
// between the lock and the access, so a[g] need not be protected by m[g].
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[4];
pthread_mutex_t m[4];
int g;
pthread_mutex_t gl = PTHREAD_MUTEX_INITIALIZER;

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
  pthread_mutex_lock(&gl);
  g = __VERIFIER_nondet_int() & 3;
  pthread_mutex_unlock(&gl);
  return NULL;
}

int main() {
  for (int k = 0; k < 4; k++)
    pthread_mutex_init(&m[k], NULL);
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t, NULL);
  pthread_create(&id2, NULL, setter, NULL);
  pthread_mutex_lock(&gl);
  pthread_mutex_t *held = &m[g];
  pthread_mutex_lock(&m[g]);
  pthread_mutex_unlock(&gl);
  // setter may change g here
  pthread_mutex_lock(&gl);
  a[g]++; // RACE!
  pthread_mutex_unlock(&gl);
  pthread_mutex_unlock(held);
  return 0;
}
