// PARAM: --set ana.activated[+] region
// strtok_r stores the rest of its string, inside the first field of a fresh block, into a
// global through its saveptr argument; the thread writes another field through it.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct pl { char s[16]; int v; };
char *gsave;
void *t(void *a) {
  struct pl *q = (struct pl *)(gsave - 2); /* gsave == p->s + 2 */
  q->v = 1; // RACE!
  return 0;
}
int main() {
  struct pl *p = malloc(sizeof *p);
  strcpy(p->s, "a b");
  char *tok = strtok_r(p->s, " ", &gsave);
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return tok[0] == 'a' ? 0 : 1;
}
