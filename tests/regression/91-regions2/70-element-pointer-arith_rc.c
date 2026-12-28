// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// self[0] points to its own element; the pointer after it points to the next one.
#include <pthread.h>
#include <stdlib.h>

struct node { int v; };
struct dev { pthread_mutex_t m; struct node *cur; struct dev *self[2]; } dev[4];

void *t(void *arg) {
  int i = 1;
  pthread_mutex_lock(&dev[i].m);
  struct dev *q = dev[i].self[0] + 1;
  struct node *p = q->cur;
  p->v++; // RACE!
  pthread_mutex_unlock(&dev[i].m);
  return 0;
}
int main(void) {
  pthread_t id; int a, i = 1, j = 2;
  for (a = 0; a < 4; a++) pthread_mutex_init(&dev[a].m, 0);
  dev[i].self[0] = &dev[i];
  dev[j].cur = calloc(1, sizeof(struct node));
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&dev[j].m);
  struct node *r = dev[j].cur;
  r->v++; // RACE!
  pthread_mutex_unlock(&dev[j].m);
  pthread_join(id, 0);
  return 0;
}
