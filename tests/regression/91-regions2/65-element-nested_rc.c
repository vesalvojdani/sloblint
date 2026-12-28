// PARAM: --set ana.activated[+] region
// The element is an inner one: the node moves from a[0] to b[0] of dev[1].q[0] through the field h.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct in { struct node *h; struct node *a[2]; struct node *b[2]; };
struct dev { struct node *cur; struct in q[2]; } dev[4];
pthread_mutex_t ma = PTHREAD_MUTEX_INITIALIZER, mb = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  pthread_mutex_lock(&mb);
  struct node *q = dev[1].q[0].b[0];
  q->v = 1; // RACE!
  pthread_mutex_unlock(&mb);
  return 0;
}
int main(void) {
  pthread_t id; int j = 0;
  dev[1].q[0].a[0] = calloc(1, sizeof(struct node));
  dev[1].q[j].h = dev[1].q[j].a[0];
  dev[1].q[0].b[0] = dev[1].q[0].h;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&ma);
  struct node *p = dev[1].q[0].a[0];
  p->v = 2; // RACE!
  pthread_mutex_unlock(&ma);
  pthread_join(id, 0);
  return 0;
}
