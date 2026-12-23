// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// An own memcpy moves the node from bucket 0 to another variable and from there to bucket 1.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; } *tab[2], *other;
pthread_mutex_t lock[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
void copy(void *d, const void *s, size_t n) {
  char *a = d;
  const char *b = s;
  while (n--)
    *a++ = *b++;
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
  copy(&other, &tab[0], sizeof other);
  copy(&tab[1], &other, sizeof other);
  pthread_create(&id, 0, user, 0);
  pthread_mutex_lock(&lock[i]);
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&lock[i]);
  pthread_join(id, 0);
  return 0;
}
