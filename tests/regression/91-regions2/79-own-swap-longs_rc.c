// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own swap of longs, as in the qsort of BSD, moves the node from bucket 0 to bucket 1.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; } *tab[2];
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
void swap(char *x, char *y) {
  long *a = (long *)x, *b = (long *)y;
  long t = *a;
  *a = *b;
  *b = t;
}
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
  swap((char *)&tab[0], (char *)&tab[1]);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
