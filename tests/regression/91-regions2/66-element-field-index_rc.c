// PARAM: --set ana.activated[+] region
// As 64 with an index variable.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct dev { struct node *cur; struct node *rx[2]; struct node *tx[2]; } dev[4];
pthread_mutex_t mrx = PTHREAD_MUTEX_INITIALIZER, mtx = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  int i = 1;
  pthread_mutex_lock(&mtx);
  struct node *q = dev[i].tx[0];
  q->v = 1; // RACE!
  pthread_mutex_unlock(&mtx);
  return 0;
}
int main(void) {
  pthread_t id; int i = 1;
  struct node *n = calloc(1, sizeof(struct node));
  dev[i].rx[0] = n;
  dev[i].cur = dev[i].rx[0];
  dev[i].tx[0] = dev[i].cur;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&mrx);
  struct node *p = dev[i].rx[0];
  p->v = 2; // RACE!
  pthread_mutex_unlock(&mrx);
  pthread_join(id, 0);
  return 0;
}
