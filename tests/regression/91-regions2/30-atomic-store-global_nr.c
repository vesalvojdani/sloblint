// PARAM: --set ana.activated[+] region
// Atomic stores and exchanges of a pointer into a global link the global only with the stored value: the two lists, each under its own mutex, stay apart.
#include <pthread.h>
#include <stdlib.h>
struct s { int datum; struct s *next; } *A, *B;
extern void atomic_store_explicit(struct s **obj, struct s *desired, int order);
pthread_mutex_t A_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B_mutex = PTHREAD_MUTEX_INITIALIZER;
struct s *new(int x) {
  struct s *p = malloc(sizeof(struct s));
  p->datum = x; p->next = NULL;
  return p;
}
void *t_fun(void *arg) {
  struct s *a = arg;
  struct s *p = new(7);
  pthread_mutex_lock(&A_mutex);
  p->next = a;
  __atomic_store_n(&A, p, __ATOMIC_SEQ_CST);
  a->datum++; // NORACE
  pthread_mutex_unlock(&A_mutex);
  return NULL;
}
int main() {
  pthread_t t1;
  struct s *a = new(3);
  __atomic_store_n(&A, a, __ATOMIC_SEQ_CST);
  struct s *b = new(5);
  __atomic_exchange_n(&B, b, __ATOMIC_SEQ_CST);
  pthread_create(&t1, NULL, t_fun, a);
  struct s *p = new(9);
  pthread_mutex_lock(&B_mutex);
  p->next = b;
  atomic_store_explicit(&B, p, 5);
  b->datum++; // NORACE
  pthread_mutex_unlock(&B_mutex);
  return 0;
}
