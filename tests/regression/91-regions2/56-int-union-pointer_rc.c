// PARAM: --set ana.activated[+] region
// decode stores the integer ga, the address of g, through a pointer to a union member. The union is read at
// its pointer member.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
long ga;
union word { long l; struct node **out; };
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
void decode(long *l) { *l = ga; }
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  union word *u = malloc(sizeof(union word));
  ga = (long)&g;
  decode(&u->l);
  *u->out = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
