// PARAM: --set ana.activated[+] region
// READ_ONCE of the Linux kernel copies the pointer g as an integer into a local union. The block p is
// stored through the copy, so the other thread reaches it.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
static void read_once_size(const volatile void *p, void *res, int size) {
  switch (size) {
    case 4: *(unsigned int *)res = *(volatile unsigned int *)p; break;
    case 8: *(unsigned long *)res = *(volatile unsigned long *)p; break;
    default: __builtin_memcpy(res, (const void *)p, size);
  }
}
#define READ_ONCE(x) ({ union { __typeof__(x) val; char c[1]; } u; read_once_size(&(x), u.c, sizeof(x)); u.val; })
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g->next, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  g = calloc(1, sizeof(struct node));
  struct node *p = calloc(1, sizeof(struct node));
  struct node *h = READ_ONCE(g);
  h->next = p;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
