// PARAM: --set ana.activated[+] region
// inet_ntop returns its destination, the first field of a fresh block, which main stores
// into a global; the thread writes another field of the block through the global.
#include <pthread.h>
#include <stdlib.h>
#include <arpa/inet.h>
struct pl { char s[16]; int v; };
char *gq;
void *t(void *x) { ((struct pl *)gq)->v = 1; return 0; } // RACE!
int main(void) {
  struct pl *p = malloc(sizeof *p);
  struct in_addr a = { 0 };
  gq = (char *)inet_ntop(AF_INET, &a, p->s, sizeof p->s);   /* returns p->s == (char *)p */
  pthread_t th; pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
