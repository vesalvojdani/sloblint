// PARAM: --set ana.activated[+] region
// load reads a pointer variable as a long, as xchg and READ_ONCE do, and its result goes into g.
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
long load(long *l) { return *l; }
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  g = (struct node *)load((long *)&p);
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
