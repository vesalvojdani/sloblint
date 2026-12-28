// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --enable ana.sv-comp.functions
// Every thread locks the mutex of the element that it uses, but two elements contain the same pointer.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int();

struct data { int d; };
struct elem {
  pthread_mutex_t m;
  struct data *data;
  int *number;
};
struct outer { struct data *cells[2]; };

pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

struct data member, own_member, cell;
int number, own_number, element, own_element;

int *elements[2] = {&element, &element};
struct outer outer = {{&cell, &cell}};
struct outer *outers[2] = {&outer, &outer};

void by_pointer(struct elem *p) {
  pthread_mutex_lock(&p->m);
  p->data->d++; // RACE!
  *p->number = 1; // RACE!
  pthread_mutex_unlock(&p->m);
}

void by_local(void) {
  struct elem e;
  pthread_mutex_init(&e.m, NULL);
  e.data = &own_member;
  e.number = &own_number;
  pthread_mutex_lock(&e.m);
  e.data->d++; // RACE!
  *e.number = 1; // RACE!
  pthread_mutex_unlock(&e.m);
}

void by_index(int i) {
  struct data d = {1};
  pthread_mutex_lock(&m[i]);
  *elements[i] = 1; // RACE!
  *outers[i]->cells[0] = d; // RACE!  Two pointers behind the locked element, the second with a constant index.
  pthread_mutex_unlock(&m[i]);
}

void by_local_index(int i) {
  int *own_elements[2] = {&own_element, &own_element};
  pthread_mutex_lock(&m[i]);
  *own_elements[i] = 1; // RACE!
  pthread_mutex_unlock(&m[i]);
}

void *t_fun(void *arg) {
  int i = __VERIFIER_nondet_int() & 1;
  by_pointer(arg);
  by_local();
  by_index(i);
  by_local_index(i);
  return NULL;
}

struct elem *new_elem(void) {
  struct elem *p = malloc(sizeof(struct elem));
  pthread_mutex_init(&p->m, NULL);
  p->data = &member;
  p->number = &number;
  return p;
}

int main(void) {
  pthread_t id1, id2;
  struct elem *p1 = new_elem(), *p2 = new_elem();
  pthread_create(&id1, NULL, t_fun, p1);
  pthread_create(&id2, NULL, t_fun, p2);
  pthread_join(id1, NULL);
  pthread_join(id2, NULL);
  return 0;
}
