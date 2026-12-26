// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// Twin of 56, 57 and 58: a private copy of the shared index keeps the per-element
// lock m[i] matched with the access a[i].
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
    a[j]++; // NORACE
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
  int i = g;
  pthread_mutex_unlock(&gl);
  pthread_mutex_lock(&m[i]);
  a[i]++; // NORACE
  pthread_mutex_unlock(&m[i]);
  return 0;
}
