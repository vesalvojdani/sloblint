// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// The bytes of n->next, the address of p, are copied into g; n is the new block or the shared one.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct node { int v; struct node *next; long a; };
struct node *g;
struct node *shared;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  shared = calloc(1, sizeof(struct node));
  struct node *p = calloc(1, sizeof(struct node));
  struct node *n = calloc(1, sizeof(struct node));
  n->next = p;
  if (__VERIFIER_nondet_int())
    n = shared;
  for (int k = 0; k < sizeof(g); k++)
    ((char *)&g)[k] = ((char *)&n->next)[k];
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
