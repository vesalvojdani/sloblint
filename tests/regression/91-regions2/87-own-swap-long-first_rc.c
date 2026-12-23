// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own swap by longs of structs that begin with a long.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct slot { long key; struct node *n; } tab[2];
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
void swap(void *x, void *y, size_t n) {
  long *a = x, *b = y;
  for (n /= sizeof(long); n; n--, a++, b++) {
    long t = *a;
    *a = *b;
    *b = t;
  }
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
  swap(&tab[0], &tab[1], sizeof tab[0]);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
