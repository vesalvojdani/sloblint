// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"  --set ana.activated[+] "'region'"  --set exp.region-offsets true
// h = &c.slot[i]; h += one makes h point to bucket 1 while main holds the lock c.m[i] of
// bucket 0; the access through *h races with the thread's access under c.m[1].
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
void *t(void *arg) {
  int j = one;
  pthread_mutex_lock(&c.m[j]);
  struct node *p = c.slot[j];
  p->datum++; // RACE!
  pthread_mutex_unlock(&c.m[j]);
  return 0;
}
int main(int argc, char **argv) {
  init(argc);
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  int i = zero;
  struct node **h = &c.slot[i];
  h += one;
  pthread_mutex_lock(&c.m[i]);
  struct node *p = *h;
  p->datum++; // RACE!
  pthread_mutex_unlock(&c.m[i]);
  pthread_join(id, 0);
  return 0;
}
