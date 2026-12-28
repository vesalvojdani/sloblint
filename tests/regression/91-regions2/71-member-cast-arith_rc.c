// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// A pointer to the first member, cast to the struct, plus one: the next element.
#include <pthread.h>
#include <stdlib.h>

struct node { int v; };
struct dev { struct node *rx[2]; struct node *tx[2]; pthread_mutex_t m; } dev[4];
void *t(void *arg) {
  int i = 1;
  pthread_mutex_lock(&dev[i].m);
  struct dev *q = (struct dev *) &dev[i].rx[0] + 1;
  struct node *p = q->tx[0];
  p->v++; // RACE!
  pthread_mutex_unlock(&dev[i].m);
  return 0;
}
int main(void) {
  pthread_t id; int a, j = 2;
  for (a = 0; a < 4; a++) pthread_mutex_init(&dev[a].m, 0);
  dev[j].tx[0] = calloc(1, sizeof(struct node));
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&dev[j].m);
  struct node *r = dev[j].tx[0];
  r->v++; // RACE!
  pthread_mutex_unlock(&dev[j].m);
  pthread_join(id, 0);
  return 0;
}
