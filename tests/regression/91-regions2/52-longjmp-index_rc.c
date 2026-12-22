// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// p = slot[i] with i = 0. The longjmp assigns 1 to i, and p is then written under m[1].
#include <pthread.h>
#include <setjmp.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct node { int v; };
struct node *slot[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
jmp_buf env;
void *t(void *arg) {
  int k = __VERIFIER_nondet_int();
  if (k < 0 || k >= 4) return 0;
  pthread_mutex_lock(&m[k]);
  slot[k]->v = 1; // RACE!
  pthread_mutex_unlock(&m[k]);
  return 0;
}
int main(void) {
  pthread_t id;
  int i;
  struct node *volatile p;
  for (int k = 0; k < 4; k++) slot[k] = calloc(1, sizeof(struct node));
  pthread_create(&id, 0, t, 0);
  i = setjmp(env);
  if (i == 0) {
    p = slot[i];
    longjmp(env, 1);
  }
  pthread_mutex_lock(&m[i]);
  p->v = 2; // RACE!
  pthread_mutex_unlock(&m[i]);
  pthread_join(id, 0);
  return 0;
}
