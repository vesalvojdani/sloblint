// PARAM: --set ana.activated[+] region
// The pointer g is copied byte by byte into the local h, and p is stored through h.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g->next, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  g = calloc(1, sizeof(struct node));
  struct node *p = calloc(1, sizeof(struct node));
  struct node *h;
  for (int k = 0; k < sizeof(g); k++)
    ((char *)&h)[k] = ((char *)&g)[k];
  h->next = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
