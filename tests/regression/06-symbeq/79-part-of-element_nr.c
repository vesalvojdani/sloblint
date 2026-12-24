// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set ana.activated[+] region --enable exp.region-offsets --enable ana.sv-comp.functions
// Twin of 78: the accessed memory is a part of the locked element, or the elements contain different pointers.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int();

struct data { int d; };
struct elem {
  pthread_mutex_t m;
  struct data data;
  int numbers[4];
};

pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
struct elem elems[2];
struct data *cells[2];

void by_pointer(struct elem *p, int j) {
  struct data d = {1};
  int *q = &p->data.d;
  pthread_mutex_lock(&p->m);
  p->data.d++; // NORACE
  p->data = d; // NORACE
  *q = 1; // NORACE
  p->numbers[j] = 1; // NORACE
  pthread_mutex_unlock(&p->m);
}

void by_index(int i) {
  struct data d = {1};
  int *q = &elems[i].numbers[3];
  pthread_mutex_lock(&m[i]);
  elems[i].numbers[2] = 1; // NORACE
  *q = 1; // NORACE
  cells[i]->d++; // NORACE
  *cells[i] = d; // NORACE
  pthread_mutex_unlock(&m[i]);
}

void *t_fun(void *arg) {
  int i = __VERIFIER_nondet_int() & 1, j = __VERIFIER_nondet_int() & 1;
  by_pointer(arg, j);
  by_index(i);
  return NULL;
}

int main(void) {
  pthread_t id1, id2;
  struct elem *p;
  cells[0] = malloc(sizeof(struct data));
  cells[1] = malloc(sizeof(struct data));
  p = calloc(1, sizeof(struct elem));
  pthread_mutex_init(&p->m, NULL);
  pthread_create(&id1, NULL, t_fun, p);
  pthread_create(&id2, NULL, t_fun, p);
  pthread_join(id1, NULL);
  pthread_join(id2, NULL);
  return 0;
}
