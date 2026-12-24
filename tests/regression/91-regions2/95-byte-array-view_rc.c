// PARAM: --set ana.activated[+] region
// A pointer is copied by bytes from one variable to another, through pointers to an array of bytes.
#include <pthread.h>
#include <stdlib.h>

struct node { int data; };
typedef unsigned char bytes[sizeof(void *)];

struct node *g;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  g->data++; // RACE!
  pthread_mutex_unlock(&A);
  return NULL;
}

void copy(bytes *d, const bytes *s) {
  for (int i = 0; i < (int)sizeof(void *); i++)
    (*d)[i] = (*s)[i];
}

int main(void) {
  struct node *p = malloc(sizeof(struct node));
  pthread_t id;
  if (!p)
    exit(1);
  p->data = 0;
  copy((bytes *)&g, (const bytes *)&p);

  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&B);
  p->data++; // RACE!
  pthread_mutex_unlock(&B);
  pthread_join(id, NULL);
  return 0;
}
