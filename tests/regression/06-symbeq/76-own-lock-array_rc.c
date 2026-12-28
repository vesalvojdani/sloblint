// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set ana.activated[+] region --enable exp.region-offsets --enable ana.sv-comp.functions
// Every thread locks the mutex with the index of the accessed element, but in an array of its own.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int();

struct node { int data; };
struct locks { pthread_mutex_t m[2]; };

int by_local[2], by_pointer[2], by_formal[2], by_thread[2], by_static_thread[2], in_callee[2];
struct node *slot[2];

void init(pthread_mutex_t *m) {
  pthread_mutex_init(&m[0], NULL);
  pthread_mutex_init(&m[1], NULL);
}

void f_local(int i) {
  pthread_mutex_t m[2];
  init(m);
  pthread_mutex_lock(&m[i]);
  by_local[i]++; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void f_pointer(int i) {
  pthread_mutex_t m[2];
  pthread_mutex_t *p = &m[i];
  init(m);
  pthread_mutex_lock(p);
  by_pointer[i]++; // RACE!
  pthread_mutex_unlock(p);
}

void f_formal(struct locks l, int i) {
  init(l.m);
  pthread_mutex_lock(&l.m[i]);
  by_formal[i]++; // RACE!
  pthread_mutex_unlock(&l.m[i]);
}

__thread pthread_mutex_t thread_locks[2];

void f_thread(int i) {
  init(thread_locks);
  pthread_mutex_lock(&thread_locks[i]);
  by_thread[i]++; // RACE!
  pthread_mutex_unlock(&thread_locks[i]);
}

void f_static_thread(int i) {
  static __thread pthread_mutex_t m[2];
  init(m);
  pthread_mutex_lock(&m[i]);
  by_static_thread[i]++; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void callee(int j) {
  in_callee[j]++; // RACE!
}

void f_caller(int i) {
  pthread_mutex_t m[2];
  init(m);
  pthread_mutex_lock(&m[i]);
  callee(i);
  pthread_mutex_unlock(&m[i]);
}

void f_heap(int i) {
  pthread_mutex_t m[2];
  struct node *p = slot[i];
  init(m);
  pthread_mutex_lock(&m[i]);
  p->data++; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void *t_fun(void *arg) {
  struct locks l;
  int i = __VERIFIER_nondet_int() & 1;
  f_local(i);
  f_pointer(i);
  f_formal(l, i);
  f_thread(i);
  f_static_thread(i);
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
