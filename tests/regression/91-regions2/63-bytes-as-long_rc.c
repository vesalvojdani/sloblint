// PARAM: --set ana.activated[+] region
// The bytes of the pointer p are copied into a character buffer, which is read as a long.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
void copy(char *d, const char *s, int n) {
  for (int i = 0; i < n; i++)
    d[i] = s[i];
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  char *buf = malloc(sizeof(struct node *));
  copy(buf, (char *)&p, sizeof(struct node *));
  long *l = (long *)buf;
  g = (struct node *)*l;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
