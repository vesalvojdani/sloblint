// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// The elements that qsort swaps byte by byte begin with characters, so the address of the first byte looks like that of the name.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct node { int v; };
struct slot { char name[8]; struct node *n; } tab[2];
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
int cmp(const void *a, const void *b) {
  return strcmp(((struct slot *)b)->name, ((struct slot *)a)->name);
}
void *user(void *arg) {
  int i = 1;
  pthread_mutex_lock(&lock[i]);
  struct node *p = tab[i].n;
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  return 0;
}
int main(void) {
  pthread_t id;
  int i = 0;
  tab[0].n = calloc(1, sizeof(struct node));
  struct node *p = tab[i].n;
  strcpy(tab[0].name, "a");
  strcpy(tab[1].name, "b");
  qsort(tab, 2, sizeof tab[0], cmp);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
