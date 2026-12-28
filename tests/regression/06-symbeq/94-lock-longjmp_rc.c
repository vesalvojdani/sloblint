// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks
// longjmp assigns another value to the variable of a held lock.
#include <pthread.h>
#include <setjmp.h>

int a[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
jmp_buf env;

void *t(void *arg) {
  for (int k = 0; k < 4; k++) {
    pthread_mutex_lock(&m[k]);
    a[k]++; // RACE!
    pthread_mutex_unlock(&m[k]);
  }
  return NULL;
}

int main(void) {
  pthread_t id;
  int i;
  pthread_create(&id, NULL, t, NULL);
  i = setjmp(env); // 0, and 1 after the longjmp
  if (i == 0) {
    pthread_mutex_lock(&m[i]);
    longjmp(env, 1);
  }
  a[i]++; // RACE!
  pthread_mutex_unlock(&m[0]);
  pthread_join(id, NULL);
  return 0;
}
