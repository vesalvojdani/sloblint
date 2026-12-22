// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// p is a node of a[i] or of b[j], and main holds m[i], which protects only a[i]. The thread writes the node of
// b[k] under m[k].
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct node { int v; };
struct node *a[4], *b[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
void *t(void *arg) {
  int k = __VERIFIER_nondet_int();
  if (k < 0 || k >= 4) return 0;
  pthread_mutex_lock(&m[k]);
  b[k]->v = 1; // RACE!
  pthread_mutex_unlock(&m[k]);
  return 0;
}
int main(void) {
  pthread_t id;
  for (int k = 0; k < 4; k++) {
    a[k] = calloc(1, sizeof(struct node));
    b[k] = calloc(1, sizeof(struct node));
  }
  int i = __VERIFIER_nondet_int(), j = __VERIFIER_nondet_int();
  if (i < 0 || i >= 4 || j < 0 || j >= 4) return 0;
  pthread_create(&id, 0, t, 0);
  struct node *p = i == 1 ? b[j] : a[i];
  pthread_mutex_lock(&m[i]);
  p->v = 2; // RACE!
  pthread_mutex_unlock(&m[i]);
  pthread_join(id, 0);
  return 0;
}
