// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --enable ana.sv-comp.functions
// Casts in the address of the access and in the address of the mutex.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int();

struct elem { pthread_mutex_t m; pthread_mutex_t locks[2]; int data, more; };
struct pair { struct elem first, second; };

struct pair pair = {{PTHREAD_MUTEX_INITIALIZER}, {PTHREAD_MUTEX_INITIALIZER}};
pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
_Alignas(long) int wide[2];

void first(struct pair *p) {
  pthread_mutex_lock(&((struct elem *)p)->m); // mutex of p->first
  p->second.data++; // RACE!
  pthread_mutex_unlock(&((struct elem *)p)->m);
}

void second(struct elem *e) {
  pthread_mutex_lock(&e->m);
  e->data++; // RACE!
  pthread_mutex_unlock(&e->m);
}

void element(int i) {
  pthread_mutex_lock(&m[i]);
  wide[i] = 1; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void two_elements(int i) {
  pthread_mutex_lock(&m[i]);
  *(long *)&wide[i] = 1; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void through_void(void *arg) {
  pthread_mutex_lock(&((struct elem *)arg)->locks[0]);
  ((struct elem *)arg)->more++; // NORACE
  pthread_mutex_unlock(&((struct elem *)arg)->locks[0]);
}

void *t_fun(void *arg) {
  second(&pair.second);
  element(__VERIFIER_nondet_int() & 1);
  through_void(arg);
  return NULL;
}

int main(void) {
  pthread_t id;
  int i = 0;
  struct elem *e = calloc(1, sizeof(struct elem));
  pthread_mutex_init(&e->locks[0], NULL);
  pthread_create(&id, NULL, t_fun, e);
  first(&pair);
  two_elements(i);
  through_void(e);
  pthread_join(id, NULL);
  return 0;
}
