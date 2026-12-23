// PARAM: --set ana.activated[+] region
// A struct that holds one new block twice is copied into the element: two names for the block in one store.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct two { struct node *a[2]; struct node *b[2]; };
struct dev { int n; struct two q; } dev[4];
pthread_mutex_t ma = PTHREAD_MUTEX_INITIALIZER, mb = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  pthread_mutex_lock(&mb);
  struct node *q = dev[1].q.b[0];
  q->v = 1; // RACE!
  pthread_mutex_unlock(&mb);
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *n = calloc(1, sizeof(struct node));
  struct two s = { { n, 0 }, { n, 0 } };
  dev[1].q = s;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&ma);
  struct node *p = dev[1].q.a[0];
  p->v = 2; // RACE!
  pthread_mutex_unlock(&ma);
  pthread_join(id, 0);
  return 0;
}
