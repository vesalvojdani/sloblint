// PARAM: --set ana.activated[+] region
// A node moves from dev[1].rx[0] to dev[1].tx[0] through the field cur of the same element; it stays in rx[0].
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct dev { struct node *cur; struct node *rx[2]; struct node *tx[2]; } dev[4];
pthread_mutex_t mrx = PTHREAD_MUTEX_INITIALIZER, mtx = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  pthread_mutex_lock(&mtx);
  struct node *q = dev[1].tx[0];
  q->v = 1; // RACE!
  pthread_mutex_unlock(&mtx);
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *n = calloc(1, sizeof(struct node));
  dev[1].rx[0] = n;
  dev[1].cur = dev[1].rx[0];
  dev[1].tx[0] = dev[1].cur;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&mrx);
  struct node *p = dev[1].rx[0];
  p->v = 2; // RACE!
  pthread_mutex_unlock(&mrx);
  pthread_join(id, 0);
  return 0;
}
