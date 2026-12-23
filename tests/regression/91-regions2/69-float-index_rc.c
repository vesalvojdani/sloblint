// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// f + 1.0 is rounded: (int) (f - 1.0) is 1 after it, and (int) f was 0 before.
#include <pthread.h>
#include <stdlib.h>

struct node { int v; };
struct dev { pthread_mutex_t m; struct node *cur; } dev[4];
static void work(int i) {
  pthread_mutex_lock(&dev[i].m);
  struct node *p = dev[i].cur;
  if (p) p->v++; // RACE!
  pthread_mutex_unlock(&dev[i].m);
}
void *t(void *arg) { work(0); return 0; }
int main(void) {
  pthread_t id; int a;
  for (a = 0; a < 4; a++) pthread_mutex_init(&dev[a].m, 0);
  double f = 0.99999999999999988;
  dev[(int) f].cur = calloc(1, sizeof(struct node));
  struct dev *d = &dev[(int) f];
  f = f + 1.0;
  dev[(int) (f - 1.0)].cur = d->cur;
  pthread_create(&id, 0, t, 0);
  work(1);
  pthread_join(id, 0);
  return 0;
}
