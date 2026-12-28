// PARAM: --set ana.activated[+] region
// The assembly stores the address of its memory operand x into gx; the pointer that main then assigns to
// x is read through gx. No & is applied to x.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; long a; };
struct node *g;
struct node **gx;
void *t(void *arg) {
  struct node *q = __atomic_load_n(&g, __ATOMIC_SEQ_CST);
  if (q)
    q->v = 1; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct node *volatile x;
  asm volatile ("leaq %1, %%rax; movq %%rax, %0" : "=m"(gx), "=m"(x) : : "rax");
  x = p;
  g = *gx;
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
