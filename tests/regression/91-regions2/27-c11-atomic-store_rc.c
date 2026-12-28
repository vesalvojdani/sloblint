// PARAM: --set ana.activated[+] region
// The C11 function atomic_store_explicit stores its second argument through its first: main publishes a fresh block with it.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
extern void atomic_store_explicit(struct pl **obj, struct pl *desired, int order);
struct pl *g;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *t(void *a) {
  struct pl *q;
  pthread_mutex_lock(&m);
  q = g;
  pthread_mutex_unlock(&m);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *p = malloc(sizeof *p);
  pthread_mutex_lock(&m);
  atomic_store_explicit(&g, p, 5);
  pthread_mutex_unlock(&m);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
