// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --enable ana.sv-comp.functions
// As 76, for a local variable of main, which a second thread calls.
#include <pthread.h>
extern int __VERIFIER_nondet_int();

int a[2];
int main(void);

void *t_fun(void *arg) {
  main();
  return NULL;
}

int main(void) {
  static int calls;
  static pthread_mutex_t calls_mutex = PTHREAD_MUTEX_INITIALIZER;
  pthread_mutex_t m[2];
  pthread_t id;
  int i = __VERIFIER_nondet_int() & 1;

  pthread_mutex_lock(&calls_mutex);
  int call = calls++;
  pthread_mutex_unlock(&calls_mutex);

  if (call == 0)
    pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_init(&m[0], NULL);
  pthread_mutex_init(&m[1], NULL);
  pthread_mutex_lock(&m[i]);
  a[i]++; // RACE!
  pthread_mutex_unlock(&m[i]);
  if (call == 0)
    pthread_join(id, NULL);
  return 0;
}
