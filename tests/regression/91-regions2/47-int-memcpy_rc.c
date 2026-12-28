// PARAM: --set ana.activated[+] region
// The integer ga holds the address of g. It is copied into a new block, and from there with memcpy into
// a pointer.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct node { int v; struct node *next; long a; };
struct node *g;
long ga;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct node *n = calloc(1, sizeof(struct node)), **out;
  ga = (long)&g;
  n->a = ga;
  memcpy(&out, &n->a, sizeof(out));
  *out = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
