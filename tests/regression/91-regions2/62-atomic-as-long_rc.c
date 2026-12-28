// PARAM: --set ana.activated[+] region
// The pointer n->next is read as a long by an atomic builtin, and the result goes into g.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
long fetch(long *l) { return __atomic_fetch_add(l, 0, __ATOMIC_SEQ_CST); }
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct node *n = calloc(1, sizeof(struct node));
  n->next = p;
  g = (struct node *)fetch((long *)&n->next);
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
