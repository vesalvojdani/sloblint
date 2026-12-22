// PARAM: --set ana.activated[+] region
// The assembly exchanges n and g: it also reads its operand n, which has constraint "+".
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
  struct node *n = p;
  asm volatile ("xchgq %0, %1" : "+r"(n), "+m"(g) : : "memory");
  pthread_create(&id, 0, t, 0);
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
