// PARAM: --set ana.activated[+] region
// va_arg assigns the elements of a local array; the block of main is stored through one of them into g.
#include <pthread.h>
#include <stdlib.h>
#include <stdarg.h>
struct node { int v; struct node *next; long a; };
struct node *g;
void publish(struct node *p, ...) {
  va_list ap;
  struct node **outs[2];
  va_start(ap, p);
  for (int i = 0; i < 2; i++)
    outs[i] = va_arg(ap, struct node **);
  va_end(ap);
  *outs[1] = p;
}
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct node *other;
  publish(p, &other, &g);
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
