// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// Two lists in arrays of one element, each under its own lock, with nodes from one allocation site. The new block in buf
// does not connect the lists. No race.
#include <pthread.h>
#include <stdlib.h>
struct node { struct node *next; int v; };
struct dev { pthread_mutex_t m; char *buf; struct node *rx[2]; struct node *tx[2]; } dev[4];
pthread_mutex_t g = PTHREAD_MUTEX_INITIALIZER;
extern int __VERIFIER_nondet_int(void);
static struct node *new_node(void) { return calloc(1, sizeof(struct node)); }
static void receive(int i) {
  struct node *n = new_node(), *p;
  if (!n) return;
  pthread_mutex_lock(&dev[i].m);
  n->next = dev[i].rx[0];
  dev[i].rx[0] = n;
  for (p = dev[i].rx[0]; p; p = p->next)
    p->v++; // NORACE
  pthread_mutex_unlock(&dev[i].m);
}
static void send(int i) {
  struct node *n = new_node(), *p;
  if (!n) return;
  pthread_mutex_lock(&g);
  n->next = dev[i].tx[0];
  dev[i].tx[0] = n;
  for (p = dev[i].tx[0]; p; p = p->next)
    p->v++; // NORACE
  pthread_mutex_unlock(&g);
}
static void work(void) {
  int i = __VERIFIER_nondet_int();
  if (i < 0 || i >= 4) return;
  receive(i);
  send(i);
}
void *t(void *arg) { work(); return 0; }
int main(void) {
  pthread_t id;
  int k;
  for (k = 0; k < 4; k++) {
    pthread_mutex_init(&dev[k].m, 0);
    dev[k].buf = malloc(16);
  }
  pthread_create(&id, 0, t, 0);
  work();
  pthread_join(id, 0);
  return 0;
}
