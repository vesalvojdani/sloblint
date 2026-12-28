// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --enable ana.sv-comp.functions
// memset changes the element with the index of the held lock, which is not its first one.
#include <pthread.h>
#include <string.h>

int a[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

void *t_fun(void *arg) {
  int j = 0;
  pthread_mutex_lock(&m[j]);
  a[j]++; // RACE!
  pthread_mutex_unlock(&m[j]);
  return NULL;
}

int main(void) {
  int b[2] = {2, 2};
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&m[b[1]]); // m[2]
  memset(b, 0, sizeof(b)); // changes b[1]
  a[b[1]]++; // RACE!
  pthread_mutex_unlock(&m[2]);
  pthread_join(id, NULL);
  return 0;
}
