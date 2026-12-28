// PARAM: --set ana.activated[+] region --enable exp.region-offsets
// main shares only the address of y.l, but t_fun gets from there to y, by y.s to x.l, and so to x.g.
#include <pthread.h>
#include <stdlib.h>
#include <stddef.h>
struct node { int data; };
struct link { struct link *next; };
struct S { struct node *g; struct link l; };
struct T { struct link *s; struct link l; };
struct link *lp;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B = PTHREAD_MUTEX_INITIALIZER;
void *t_fun(void *arg) {
  struct T *t = (struct T *)((char *)lp - offsetof(struct T, l));
  struct S *s = (struct S *)((char *)t->s - offsetof(struct S, l));
  pthread_mutex_lock(&A);
  s->g->data++; // RACE!
  pthread_mutex_unlock(&A);
  return NULL;
}
int main() {
  pthread_t id;
  struct S x;
  struct T y;
  x.g = malloc(sizeof(struct node));
  x.g->data = 0;
  y.s = &x.l;
  lp = &y.l;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&B);
  x.g->data++; // RACE!
  pthread_mutex_unlock(&B);
  pthread_join(id, NULL);
  return 0;
}
