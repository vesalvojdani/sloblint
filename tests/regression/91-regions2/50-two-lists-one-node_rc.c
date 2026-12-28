// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set lib.activated[+] sv-comp
// The node n is in the lists of two queues; each thread holds the lock of the queue it walks.
#include <pthread.h>
#include <stdlib.h>
struct node { int v; struct node *next; };
struct queue { pthread_mutex_t m; struct node *head; };
struct queue q1 = {PTHREAD_MUTEX_INITIALIZER, 0}, q2 = {PTHREAD_MUTEX_INITIALIZER, 0};
void *t(void *arg) {
  pthread_mutex_lock(&q2.m);
  for (struct node *p = q2.head; p; p = p->next)
    p->v = 1; // RACE!
  pthread_mutex_unlock(&q2.m);
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *n = calloc(1, sizeof(struct node));
  struct node *a = calloc(1, sizeof(struct node)), *b = calloc(1, sizeof(struct node));
  a->next = n;
  b->next = n;
  q1.head = a;
  q2.head = b;
  pthread_create(&id, 0, t, 0);
  pthread_mutex_lock(&q1.m);
  for (struct node *p = q1.head; p; p = p->next)
    p->v = 2; // RACE!
  pthread_mutex_unlock(&q1.m);
  pthread_join(id, 0);
  return 0;
}
