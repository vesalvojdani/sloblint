// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own swap of bytes with two variables moves the node from bucket 0 to bucket 1.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; } *tab[2];
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
void swap(void *x, void *y, size_t n) {
  char *a = x, *b = y;
  while (n--) {
    char s = *a, t = *b;
    *a++ = t; // WARN (which array the byte comes from is not known)
    *b++ = s; // WARN
  }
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
  swap(&tab[0], &tab[1], sizeof tab[0]);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
