// PARAM: --set ana.activated[+] symb_locks --set ana.activated[+] var_eq
// The index may change between locking and the access, so different mutexes may protect data[1].
#include <pthread.h>
#include <stdatomic.h>

atomic_int x;
pthread_mutex_t ms[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
int data[2];

void *t_fun(void *arg) {
  x = !x;
  pthread_mutex_lock(&ms[x]);
  data[x]++; // RACE!
  pthread_mutex_unlock(&ms[x]);
  return NULL;
}

int main(void) {
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t_fun, NULL);
  pthread_create(&id2, NULL, t_fun, NULL);
  pthread_join(id1, NULL);
  pthread_join(id2, NULL);
  return 0;
}
