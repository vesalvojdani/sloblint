// PARAM: --set ana.activated[+] region
// The exchange publishes the node, and its result is stored in the node afterwards.
#include <pthread.h>
#include <stdlib.h>
struct node { struct node *next; int v; };
struct node *head;
void push(struct node *n) {
  n->next = __atomic_exchange_n(&head, n, __ATOMIC_ACQ_REL); // RACE!
}
void *consumer(void *arg) {
  struct node *p = __atomic_exchange_n(&head, 0, __ATOMIC_ACQ_REL);
  while (p)
    p = p->next; // RACE!
  return 0;
}
int main(void) {
  pthread_t id;
  int i;
  pthread_create(&id, 0, consumer, 0);
  for (i = 0; i < 3; i++) {
    struct node *n = calloc(1, sizeof(struct node));
    if (!n) return 0;
    push(n);
  }
  pthread_join(id, 0);
  return 0;
}
