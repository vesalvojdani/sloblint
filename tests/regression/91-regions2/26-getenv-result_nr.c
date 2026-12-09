// PARAM: --set ana.activated[+] region
// getenv returns memory of the library: storing its result into a fresh block does not connect B's list,
// whose node holds its argument, with #unknown.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
struct s { int datum; char buf[16]; struct s *next; } *A, *B;
struct env { char *v; };
pthread_mutex_t A_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B_mutex = PTHREAD_MUTEX_INITIALIZER;
struct s *new(int x) {
  struct s *p = malloc(sizeof(struct s));
  p->datum = x; p->next = NULL;
  return p;
}
void *t_fun(void *arg) {
  struct s *p = new(7);
  pthread_mutex_lock(&A_mutex);
  p->next = A->next; // NORACE
  A->next = p; // NORACE
  struct s *q = A->next; // NORACE
  q->datum++; // NORACE
  pthread_mutex_unlock(&A_mutex);
  return NULL;
}
int main() {
  pthread_t t1;
  A = new(3); B = new(5);
  pthread_create(&t1, NULL, t_fun, NULL);
  struct s *p = new(9);
  pthread_mutex_lock(&B_mutex);
  p->next = B->next; // NORACE
  B->next = p; // NORACE
  struct s *q = B->next; // NORACE
  q->datum++; // NORACE
  struct env *e = malloc(sizeof *e);
  e->v = getenv(q->buf);
  pthread_mutex_unlock(&B_mutex);
  return 0;
}
