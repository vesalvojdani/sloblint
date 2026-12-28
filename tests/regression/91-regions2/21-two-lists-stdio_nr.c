// PARAM: --set ana.activated[+] region
// Two lists of nodes from one allocation site, each under its own mutex: printing a node's
// name to stderr and reading a line into its buffer keep the node in its list's region.
#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
struct s { int datum; char *name; char buf[16]; struct s *next; } *A, *B;
pthread_mutex_t A_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t B_mutex = PTHREAD_MUTEX_INITIALIZER;
struct s *new(int x) {
  struct s *p = malloc(sizeof(struct s));
  p->datum = x; p->name = malloc(8); p->next = NULL;
  return p;
}
void *t_fun(void *arg) {
  struct s *p = new(7);
  pthread_mutex_lock(&A_mutex);
  p->next = A->next; // NORACE
  A->next = p; // NORACE
  struct s *q = A->next; // NORACE
  q->datum++; // NORACE
  fprintf(stderr, "%s\n", q->name); // NORACE
  fgets(q->buf, 10, stdin); // NORACE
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
  pthread_mutex_unlock(&B_mutex);
  return 0;
}
