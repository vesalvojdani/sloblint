// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// The result of pthread_create is stored in the block that the new thread gets.
#include <pthread.h>
#include <stdlib.h>
extern int __VERIFIER_nondet_int(void);
struct ctx { pthread_t id; int err; const pthread_attr_t *attr; };
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *worker(void *arg) {
  struct ctx *c = arg;
  if (c->err) return 0; // RACE!
  return 0;
}
int main(void) {
  int n = __VERIFIER_nondet_int();
  for (int i = 0; i < n; i++) {
    struct ctx *c = calloc(1, sizeof(struct ctx));
    if (!c) return 0;
    c->err = pthread_create(&c->id, 0, worker, c); // RACE!
  }
  return 0;
}
