// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// qsort moves the node from bucket 0 to bucket 1. The stub of qsort swaps bytes.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; } *tab[2];
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
int cmp(const void *a, const void *b) { return *(struct node **)a < *(struct node **)b ? 1 : -1; }
void *user(void *arg) {
  int i = 1;
  pthread_mutex_lock(&lock[i]);
  struct node *p = tab[i];
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  return 0;
}
int main(void) {
  pthread_t id;
  int i = 0;
  tab[0] = calloc(1, sizeof(struct node));
  struct node *p = tab[i];
  qsort(tab, 2, sizeof tab[0], cmp);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
