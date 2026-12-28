// PARAM: --set ana.activated[+] region
// memcpy copies more than the member that the character pointer points to: the pointer behind it, too.
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct node { int data; };
struct object { long refs; long first; struct node *node; };
struct entry { char name[8]; struct node *node; };
struct counts { long counts[2]; struct node *node; };

struct node *by_range, *by_word, *by_element;
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;

struct node *new_node(void) {
  struct node *n = malloc(sizeof(struct node));
  if (!n)
    exit(1);
  n->data = 0;
  return n;
}

void *t_fun(void *arg) {
  pthread_mutex_lock(&A);
  by_range->data++; // RACE!
  by_word->data++; // RACE!
  by_element->data++; // RACE!
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  struct node *p = new_node(), *q = new_node(), *r = new_node();
  struct object object = {1, 2, p};
  struct entry table[2] = {{"a", NULL}, {"b", q}};
  struct counts counts = {{1, 2}, r};
  const char *of_first = (const char *)&object.first, *of_table = (const char *)table;
  const char *of_second = (const char *)&counts.counts[1];
  uintptr_t v[2], w[4], x[2];
  pthread_t id;

  memcpy(v, of_first, sizeof(object) - offsetof(struct object, first));
  by_range = (struct node *)v[1];

  for (int i = 0; i < 4; i++)
    memcpy(&w[i], of_table + i * sizeof(w[0]), sizeof(w[0]));
  by_word = (struct node *)w[3];

  memcpy(x, of_second, sizeof(counts) - offsetof(struct counts, counts[1]));
  by_element = (struct node *)x[1];

  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&B);
  p->data++; // RACE!
  q->data++; // RACE!
  r->data++; // RACE!
  pthread_mutex_unlock(&B);
  pthread_join(id, NULL);
  return 0;
}
