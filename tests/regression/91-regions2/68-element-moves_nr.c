// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// Each element has a lock and two arrays; nodes move between the arrays of one element. No race.
#include <pthread.h>
#include <stdlib.h>
struct node { struct node *next; int v; };
struct dev { pthread_mutex_t m; struct node *cur; struct node *rx[2]; struct node *tx[2]; } dev[4];
extern int __VERIFIER_nondet_int(void);
static void work(void) {
  int i = __VERIFIER_nondet_int(), j = __VERIFIER_nondet_int();
  if (i < 0 || i >= 4 || j < 0 || j >= 2) return;
  struct node *n = calloc(1, sizeof(struct node)), *p;
  if (!n) return;
  pthread_mutex_lock(&dev[i].m);
  n->next = dev[i].rx[j];
  dev[i].rx[j] = n;
  dev[i].cur = dev[i].rx[0];
  dev[i].tx[j] = dev[i].cur;
  for (p = dev[i].tx[j]; p; p = p->next)
    p->v++; // NORACE
  pthread_mutex_unlock(&dev[i].m);
}
void *t(void *arg) { work(); return 0; }
int main(void) {
  pthread_t id;
  int k;
  for (k = 0; k < 4; k++) pthread_mutex_init(&dev[k].m, 0);
  pthread_create(&id, 0, t, 0);
  work();
  pthread_join(id, 0);
  return 0;
}
