// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
extern int __VERIFIER_nondet_int();

#include <pthread.h>

struct dev {
  pthread_mutex_t lock[2];
  int different;
  int same;
  int unknown;
} devs[4];

void *t_fun(void *arg) {
  int i = __VERIFIER_nondet_int() & 3;
  int j = __VERIFIER_nondet_int() & 1;

  pthread_mutex_lock(&devs[i].lock[0]);
  devs[i].different++; // RACE!
  devs[i].same++; // NORACE
  pthread_mutex_unlock(&devs[i].lock[0]);

  pthread_mutex_lock(&devs[i].lock[j]);
  devs[i].unknown++; // RACE!
  pthread_mutex_unlock(&devs[i].lock[j]);
  return NULL;
}

int main(void) {
  for (int i = 0; i < 4; i++) {
    pthread_mutex_init(&devs[i].lock[0], NULL);
    pthread_mutex_init(&devs[i].lock[1], NULL);
  }

  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  int i = __VERIFIER_nondet_int() & 3;
  int j = __VERIFIER_nondet_int() & 1;

  pthread_mutex_lock(&devs[i].lock[1]);
  devs[i].different++; // RACE! (other lock of the same element)
  pthread_mutex_unlock(&devs[i].lock[1]);

  pthread_mutex_lock(&devs[i].lock[0]);
  devs[i].same++; // NORACE
  pthread_mutex_unlock(&devs[i].lock[0]);

  pthread_mutex_lock(&devs[i].lock[j]);
  devs[i].unknown++; // RACE! (j may be different in the other thread)
  pthread_mutex_unlock(&devs[i].lock[j]);

  pthread_join(id, NULL);
  return 0;
}
