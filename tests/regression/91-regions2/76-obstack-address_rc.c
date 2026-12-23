// PARAM: --set ana.activated[+] region
// As in obstack.h: the difference from the null pointer is the address, and it is added to the null pointer.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; } *g;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *user(void *arg) {
  pthread_mutex_lock(&m);
  struct node *p = g;
  if (p) p->v = 2; // RACE!
  pthread_mutex_unlock(&m);
  return 0;
}
int main(void) {
  pthread_t id;
  pthread_create(&id, 0, user, 0);
  struct node *n = calloc(1, sizeof(struct node));
  if (!n) return 0;
  long a = (char *)n - (char *)0;
  pthread_mutex_lock(&m);
  g = (struct node *)((char *)0 + ((a + 7) & ~7L));
  pthread_mutex_unlock(&m);
  n->v = 1; // RACE!
  pthread_join(id, 0);
  return 0;
}
