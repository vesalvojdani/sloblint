// PARAM: --set ana.activated[+] region
// strtol stores its end pointer, which points into its string, the first field of a fresh
// block, into a local; main publishes it and the thread writes another field through it.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct pl { char s[8]; int v; };
char *gend;
void *t(void *x) { ((struct pl *)gend)->v = 1; return 0; } // RACE!
int main(void) {
  struct pl *p = malloc(sizeof *p);
  p->s[0] = 0;
  char *end;
  strtol(p->s, &end, 10);     /* no digits: end = p->s == (char *)p */
  gend = end;
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
