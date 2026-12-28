// PARAM: --set ana.activated[+] region
// Two lists from one allocation site, each under its own mutex. An integer field of a new node is computed
// from another one: the new node stays private, and the lists stay apart.
#include <pthread.h>
#include <stdlib.h>
struct node { int size, cap; struct node *next; } *A, *B;
pthread_mutex_t A_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B_mutex = PTHREAD_MUTEX_INITIALIZER;
struct node *new(int x) {
  struct node *n = malloc(sizeof(struct node));
  n->size = x; // NORACE
  n->cap = n->size * 2; // NORACE
  n->next = NULL;
  return n;
}
void *t(void *arg) {
  struct node *n = new(1);
  pthread_mutex_lock(&A_mutex);
  n->next = A;
  A = n;
  for (struct node *p = A; p; p = p->next)
    p->size++; // NORACE
  pthread_mutex_unlock(&A_mutex);
  n = new(2);
  pthread_mutex_lock(&B_mutex);
  n->next = B;
  B = n;
  for (struct node *p = B; p; p = p->next)
    p->size++; // NORACE
  pthread_mutex_unlock(&B_mutex);
  return NULL;
}
int main(void) {
  pthread_t id;
  A = new(3);
  B = new(4);
  pthread_create(&id, NULL, t, NULL);
  t(NULL);
  pthread_join(id, NULL);
  return 0;
}
