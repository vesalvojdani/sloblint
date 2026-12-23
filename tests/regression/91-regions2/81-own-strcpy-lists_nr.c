// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own strcpy into a new node does not connect the lists of the elements, each under its own lock. No race.
#include <pthread.h>
#include <stdlib.h>
struct node { struct node *next; char *name; int v; };
struct dev { pthread_mutex_t m; struct node *list; } dev[4];
extern int __VERIFIER_nondet_int(void);
void copy(char *d, const char *s) {
  while ((*d++ = *s++)) ;
}
void work(void) {
  int i = __VERIFIER_nondet_int();
  if (i < 0 || i >= 4) return;
  struct node *n = calloc(1, sizeof(struct node)), *p;
  if (!n) return;
  n->name = calloc(8, 1);
  if (!n->name) return;
  copy(n->name, "abc");
  pthread_mutex_lock(&dev[i].m);
  n->next = dev[i].list;
  dev[i].list = n;
  for (p = dev[i].list; p; p = p->next)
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
