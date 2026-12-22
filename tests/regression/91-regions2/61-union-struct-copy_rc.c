// PARAM: --set ana.activated[+] region
// The pointer p is stored in one member of a union. The other member is copied into a local struct, and its
// integer field goes into g.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
struct cmd { long kind; struct node *ptr; };
struct msg { long kind; long ptr; };
union any { struct cmd c; struct msg m; };
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  union any *u = calloc(1, sizeof(union any));
  u->c.ptr = p;
  struct msg s = u->m;
  g = (struct node *)s.ptr;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
