// PARAM: --set ana.activated[+] region
// The integer field m.ptr holds the address of g. memcpy copies m into a struct with a pointer field.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct node { int v; struct node *next; long a; };
struct node *g;
long ga;
struct msg { long kind; long ptr; };
struct cmd { long kind; struct node **out; };
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct msg m;
  struct cmd c;
  ga = (long)&g;
  m.kind = 1;
  m.ptr = ga;
  memcpy(&c, &m, sizeof(c));
  *c.out = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
