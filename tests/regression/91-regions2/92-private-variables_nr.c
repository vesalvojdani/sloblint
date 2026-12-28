// PARAM: --set ana.activated[+] region --enable exp.region-offsets
// The addresses of members of x and y stay in the thread, so the block is private. The member z.l is shared. No race.
#include <pthread.h>
#include <stdlib.h>
#include <stddef.h>
struct node { int data; };
struct link { struct link *next; };
struct S { struct node *g; struct link l; };
struct link *shared;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;
void increment(struct link *l) {
  struct S *s = (struct S *)((char *)l - offsetof(struct S, l));
  s->g->data++; // NORACE
}
void *t_fun(void *arg) {
  struct S x, y, z;
  x.g = malloc(sizeof(struct node));
  x.g->data = 0; // NORACE
  y.g = x.g;
  y.l.next = &x.l;
  increment(y.l.next);
  y.g->data++; // NORACE
  pthread_mutex_lock(&A);
  shared = &z.l;
  pthread_mutex_unlock(&A);
  return NULL;
}
int main() {
  pthread_t id;
  for (int i = 0; i < 10; i++)
    pthread_create(&id, NULL, t_fun, NULL);
  return 0;
}
