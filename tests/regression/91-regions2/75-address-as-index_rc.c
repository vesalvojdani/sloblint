// PARAM: --set ana.activated[+] region
// The published pointer is the element of an array at the null pointer whose index is the address of the new block.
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
  unsigned long a = (unsigned long)n;
  char (*z)[8] = 0;
  pthread_mutex_lock(&m);
  g = (struct node *)&(*z)[a];
  pthread_mutex_unlock(&m);
  n->v = 1; // RACE!
  pthread_join(id, 0);
  return 0;
}
