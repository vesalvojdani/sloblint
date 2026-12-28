// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// Every thread has its own x with its own locks. The name x.arr[i] is no root that a lock x.m[i] protects: the second
// thread gets from lp to the x of the first one and to its block, and holds a lock of its own x.
#include <pthread.h>
#include <stdlib.h>
struct node { int data; };
struct link { struct link *next; };
struct S { struct link l; struct node *arr[2]; struct S *peer[2]; pthread_mutex_t m[2]; };
struct link *lp;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;
extern int __VERIFIER_nondet_int(void);
void *t_fun(void *arg) {
  struct S x;
  struct node *p;
  struct node n0;
  struct link *other;
  int i = __VERIFIER_nondet_int();
  if (i < 0 || i > 1) i = 0;
  n0.data = 1;
  pthread_mutex_init(&x.m[0], NULL);
  pthread_mutex_init(&x.m[1], NULL);
  pthread_mutex_lock(&A);
  x.arr[0] = malloc(sizeof(struct node));
  x.arr[1] = malloc(sizeof(struct node));
  p = x.arr[i];
  other = lp;
  lp = &x.l;
  if (other) x.peer[i] = (struct S *)other;
  pthread_mutex_unlock(&A);
  pthread_mutex_lock(&x.m[i]);
  if (other)
    *(x.peer[i]->arr[0]) = n0; // RACE!
  else
    p->data = 2; // RACE!
  pthread_mutex_unlock(&x.m[i]);
  pthread_exit(NULL);
}
int main() {
  pthread_t id;
  for (int k = 0; k < 2; k++)
    pthread_create(&id, NULL, t_fun, NULL);
  return 0;
}
