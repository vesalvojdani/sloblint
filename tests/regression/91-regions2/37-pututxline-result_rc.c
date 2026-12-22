// PARAM: --set ana.activated[+] region
// pututxline returns its argument in glibc: the result is not memory of the library.
#include <pthread.h>
#include <stdlib.h>
#include <utmpx.h>
struct utmpx *g;
void *t(void *arg) {
  struct utmpx *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->ut_type = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct utmpx *p = calloc(1, sizeof(struct utmpx));
  g = pututxline(p);
  pthread_create(&id, 0, t, 0);
  p->ut_type = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
