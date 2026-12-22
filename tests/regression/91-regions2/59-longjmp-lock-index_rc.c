// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// The lock is m[0], and longjmp then assigns 1 to i: slot[i] is not protected by it.
#include <pthread.h>
#include <setjmp.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct node { int v; struct node *next; };
struct node *slot[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
jmp_buf env;
void *t(void *arg) {
  int k = __VERIFIER_nondet_int();
  if (k < 0 || k >= 4)
    return 0;
  pthread_mutex_lock(&m[k]);
  slot[k]->v = 1; // RACE!
  pthread_mutex_unlock(&m[k]);
  return 0;
}
int main(void) {
  pthread_t id;
  int i;
  for (int k = 0; k < 4; k++)
    slot[k] = calloc(1, sizeof(struct node));
  pthread_create(&id, 0, t, 0);
  i = setjmp(env);
  if (i == 0) {
    pthread_mutex_lock(&m[i]);
    longjmp(env, 1);
  }
  slot[i]->v = 2; // RACE!
  pthread_mutex_unlock(&m[0]);
  pthread_join(id, 0);
  return 0;
}
