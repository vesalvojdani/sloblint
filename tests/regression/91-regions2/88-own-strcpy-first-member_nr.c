// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own strcpy into the first member of an element, whose address is also that of the element, does not connect the elements.
// No race.
#include <pthread.h>
#include <stdlib.h>
struct node { struct node *next; int v; };
struct dev { char name[8]; pthread_mutex_t m; struct node *list; } dev[4];
extern int __VERIFIER_nondet_int(void);
void copy(char *d, const char *s) {
  while ((*d++ = *s++)) ;
}
void work(void) {
  int i = __VERIFIER_nondet_int();
  if (i < 0 || i >= 4) return;
  struct node *n = calloc(1, sizeof(struct node)), *p;
  if (!n) return;
  pthread_mutex_lock(&dev[i].m);
  copy(dev[i].name, "abc");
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
