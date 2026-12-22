// PARAM: --set ana.activated[+] region
// The integer ga holds the address of g. A local union takes it and is read at its pointer member.
#include <pthread.h>
#include <stdlib.h>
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
  union { long l; struct node **out; } u;
  ga = (long)&g;
  u.l = ga;
  *u.out = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
