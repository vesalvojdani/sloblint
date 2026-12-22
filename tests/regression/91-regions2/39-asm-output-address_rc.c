// PARAM: --set ana.activated[+] region
// The assembly stores the address of its memory operand p->v, which is only an output, into g.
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
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  asm volatile ("leaq %1, %%rax; movq %%rax, %0" : "=m"(g), "=m"(p->v) : : "rax");
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
