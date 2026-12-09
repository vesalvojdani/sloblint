// NOMAC PARAM: --set ana.activated[+] region
// The thread writes g2 into main's local lp through the argument &lp; main's write through
// lp races with the thread's write through g2.
#include <pthread.h>
#include <stdlib.h>

int *g1, *g2;
pthread_barrier_t b;

void *t_fun(void *arg) {
  int **pp = arg;
  *pp = g2; // main's lp now points to g2's block
  pthread_barrier_wait(&b);
  (*g2)++; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  int *lp;
  g1 = malloc(sizeof(int));
  g2 = malloc(sizeof(int));
  *g1 = 0;
  *g2 = 0;
  lp = g1;
  pthread_barrier_init(&b, NULL, 2);
  pthread_create(&id, NULL, t_fun, &lp);
  pthread_barrier_wait(&b);
  (*lp)++; // RACE!
  pthread_join(id, NULL);
  return 0;
}
