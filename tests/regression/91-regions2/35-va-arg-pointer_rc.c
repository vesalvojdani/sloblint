// PARAM: --set ana.activated[+] region
// publish takes a pointer with va_arg and stores the block of main through it into g. CIL passes the
// destination of va_arg by address without marking the variable as address-taken.
#include <pthread.h>
#include <stdlib.h>
#include <stdarg.h>
struct node { int v; struct node *next; long a; };
struct node *g;
void publish(struct node *p, ...) {
  va_list ap;
  va_start(ap, p);
  struct node **out = va_arg(ap, struct node **);
  va_end(ap);
  *out = p;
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
  publish(p, &g);
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
