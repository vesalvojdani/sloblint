// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"  --set ana.activated[+] "'region'"  --set exp.region-offsets true
// shared = c.slot[i] is read after i changes and the lock c.m[i] is taken for the new i; the
// access to the node of bucket 0 under the lock of bucket 1 races with the other thread.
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
struct node *shared;
void *t(void *arg) {
  int i = zero;
  if (arg) {
    shared = c.slot[i];
    i = one;
  }
  pthread_mutex_lock(&c.m[i]);
  struct node *q;
  if (arg) q = shared; else q = c.slot[i];
  q->datum++; // RACE!
  pthread_mutex_unlock(&c.m[i]);
  return 0;
}
int main(int argc, char **argv) {
  init(argc);
  pthread_t a, b;
  pthread_create(&a, 0, t, 0);
  pthread_create(&b, 0, t, (void *)1);
  pthread_join(a, 0); pthread_join(b, 0);
  return 0;
}
