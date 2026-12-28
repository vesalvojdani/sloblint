// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// The integer l holds the address of a local pointer or, read from memory, that of g.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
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
  struct node *x, **px = &x;
  ga = (long)&g;
  long l = (long)px;
  if (__VERIFIER_nondet_int())
    l = ga;
  *(struct node **)l = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
