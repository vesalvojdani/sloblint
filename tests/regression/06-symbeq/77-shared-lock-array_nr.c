// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set ana.activated[+] region --enable exp.region-offsets --enable ana.sv-comp.functions
// Twin of 76: all threads use the same array of mutexes.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int();

struct node { int data; };
struct locks { pthread_mutex_t m[2]; };

int by_global[2], by_pointer[2], by_static[2], in_callee[2];
struct node *slot[2];
pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

void f_global(int i) {
  pthread_mutex_lock(&m[i]);
  by_global[i]++; // NORACE
  pthread_mutex_unlock(&m[i]);
}

void f_pointer(int i) {
  pthread_mutex_t *p = &m[i];
  pthread_mutex_lock(p);
  by_pointer[i]++; // NORACE
  pthread_mutex_unlock(p);
}

void f_static(int i) {
  static struct locks l = {{PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER}};
  pthread_mutex_lock(&l.m[i]);
  by_static[i]++; // NORACE
  pthread_mutex_unlock(&l.m[i]);
}

void callee(int j) {
  in_callee[j]++; // NORACE
}

void f_caller(int i) {
  pthread_mutex_lock(&m[i]);
  callee(i);
  pthread_mutex_unlock(&m[i]);
}

void f_heap(int i) {
  struct node *p = slot[i];
  pthread_mutex_lock(&m[i]);
  p->data++; // NORACE
  pthread_mutex_unlock(&m[i]);
}

void *t_fun(void *arg) {
  int i = __VERIFIER_nondet_int() & 1;
  f_global(i);
  f_pointer(i);
  f_static(i);
  f_caller(i);
  f_heap(i);
  return NULL;
}

int main(void) {
  pthread_t id1, id2;
  slot[0] = calloc(1, sizeof(struct node));
  slot[1] = calloc(1, sizeof(struct node));
  pthread_create(&id1, NULL, t_fun, NULL);
  pthread_create(&id2, NULL, t_fun, NULL);
  pthread_join(id1, NULL);
  pthread_join(id2, NULL);
  return 0;
}
