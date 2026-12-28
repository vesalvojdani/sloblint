// PARAM: --set ana.activated[+] region
// memmem with an empty needle returns its haystack, a fresh block, which main stores into a
// global; the thread writes through the global.
#define _GNU_SOURCE
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct pl { char s[16]; int v; };
void *gq;
void *t(void *x) { ((struct pl *)gq)->v = 1; return 0; } // RACE!
int main(void) {
  struct pl *p = malloc(sizeof *p);
  gq = memmem(p, sizeof *p, "", 0);    /* empty needle: returns p */
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
