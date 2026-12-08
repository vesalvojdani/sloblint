// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"  --set ana.activated[+] "'region'"  --set exp.region-offsets true
// Another thread changes the global index g after p = c.slot[g]; main's access through p
// under c.m[g], now bucket 1's lock, races with the thread's access under bucket 0's lock.
#include <pthread.h>
#include <stdlib.h>
struct node { int datum; struct node *next; };
struct cache { struct node *slot[4]; pthread_mutex_t m[4]; } c;
int zero, one; // 0 and 1 at run time, unknown to the analysis (set from argc)
void init(int argc) {
  zero = argc - 1; one = argc;
  for (int k = 0; k < 4; k++) {
    struct node *n = malloc(sizeof(struct node));
    n->datum = 0; n->next = 0;
    c.slot[k] = n;
    pthread_mutex_init(&c.m[k], 0);
  }
}
int g;
pthread_mutex_t gl = PTHREAD_MUTEX_INITIALIZER;
void *t(void *arg) {
  int j = zero;
  pthread_mutex_lock(&c.m[j]);
  struct node *p = c.slot[j];
  p->datum++; // RACE!
  pthread_mutex_unlock(&c.m[j]);
  return 0;
}
void *setter(void *arg) {
  pthread_mutex_lock(&gl);
  g = one;
  pthread_mutex_unlock(&gl);
  return 0;
}
int main(int argc, char **argv) {
  init(argc);
  pthread_t id, id2;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&gl);
  struct node *p = c.slot[g];
  pthread_mutex_unlock(&gl);
  pthread_create(&id2, 0, setter, 0);
  pthread_join(id2, 0);
  pthread_mutex_lock(&gl);
  pthread_mutex_lock(&c.m[g]);
  p->datum++; // RACE!
  pthread_mutex_unlock(&c.m[g]);
  pthread_mutex_unlock(&gl);
  pthread_join(id, 0);
  return 0;
}
