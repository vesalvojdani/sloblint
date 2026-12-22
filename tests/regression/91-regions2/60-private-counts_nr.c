// PARAM: --set ana.activated[+] region
// Numbers go from new blocks into other new blocks and into shared memory. The blocks stay private.
#include <pthread.h>
#include <stdlib.h>
struct node { int count; int v; struct node *next; };
int total;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  struct node *m = malloc(sizeof *m), *n = malloc(sizeof *n);
  m->count = 5; m->next = 0;
  n->count = m->count + 1; n->next = m;
  int c = n->count;
  pthread_mutex_lock(&A);
  total += c + m->count;
  pthread_mutex_unlock(&A);
  m->v = 1; // NORACE
  n->next->v = 2; // NORACE
  free(m); free(n);
  return 0;
}
int main(void) {
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  t(0);
  pthread_join(id, 0);
  return 0;
}
