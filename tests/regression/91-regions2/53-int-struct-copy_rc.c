// PARAM: --set ana.activated[+] region
// The new block n holds the address of p as an integer. The integer goes into g through a struct copy.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
struct msg { long kind; long ptr; };
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct msg *n = calloc(1, sizeof(struct msg));
  n->ptr = (long)p;
  struct msg s = *n;
  g = (struct node *)s.ptr;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
