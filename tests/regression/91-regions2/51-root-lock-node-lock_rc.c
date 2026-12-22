// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// The list of qs[0] holds a queue x with a lock and a list of its own. Main walks from qs[i] under the lock of
// the root, qs[i].m; the thread uses the list of x under x->m.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct queue { pthread_mutex_t m; struct queue *head; int v; };
struct queue qs[2] = {{PTHREAD_MUTEX_INITIALIZER, 0, 0}, {PTHREAD_MUTEX_INITIALIZER, 0, 0}};
void *t(void *arg) {
  struct queue *x = qs[0].head;
  pthread_mutex_lock(&x->m);
  x->head->v = 1; // RACE!
  pthread_mutex_unlock(&x->m);
  return 0;
}
int main(void) {
  pthread_t id;
  struct queue *x = calloc(1, sizeof(struct queue)), *n = calloc(1, sizeof(struct queue));
  pthread_mutex_init(&x->m, 0);
  pthread_mutex_init(&n->m, 0);
  x->head = n;
  qs[0].head = x;
  int i = __VERIFIER_nondet_int();
  if (i < 0 || i > 1) return 0;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&qs[i].m);
  for (struct queue *p = qs[i].head; p; p = p->head)
    p->v = 2; // RACE!
  pthread_mutex_unlock(&qs[i].m);
  pthread_join(id, 0);
  return 0;
}
