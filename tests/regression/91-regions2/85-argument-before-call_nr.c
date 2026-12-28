// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// The arguments are read before the call, when the block is still new. No race.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct ctx { pthread_t id; int err; const pthread_attr_t *attr; };
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *worker(void *arg) {
  struct ctx *c = arg;
  pthread_mutex_lock(&m);
  c->attr = 0; // NORACE
  pthread_mutex_unlock(&m);
  return 0;
}
int main(void) {
  int n = __VERIFIER_nondet_int();
  for (int i = 0; i < n; i++) {
    struct ctx *c = calloc(1, sizeof(struct ctx));
    if (!c) return 0;
    pthread_t id;
    pthread_create(&id, c->attr, worker, c); // NORACE
  }
  return 0;
}
