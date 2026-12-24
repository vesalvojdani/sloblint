// PARAM: --set ana.activated[+] region
// Twin of 94 and 95: the copied characters are not part of a pointer, or a pointer is copied to a pointer.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

struct node { struct node *next; int data; char name[16]; };
struct header { int kind; char tag[4]; };
struct object { int kind; char tag[4]; struct node *node; };
struct list { char name[8]; struct node *head; };

struct node *first, *second;
struct object x, y;
struct list in, out;
char tag[4] = "abc";
pthread_mutex_t A = PTHREAD_MUTEX_INITIALIZER, B = PTHREAD_MUTEX_INITIALIZER;

struct node *new_node(void) {
  struct node *n = calloc(1, sizeof(struct node));
  if (!n)
    exit(1);
  return n;
}

void set_tag(struct header *h, const char *s) {
  for (int i = 0; i < 4; i++)
    h->tag[i] = s[i];
}

void set_name(struct list *l, const char *name, size_t n) {
  memcpy(l->name, name, n);
  l->head = new_node();
}

void copy(char *d, const char *s, size_t n) {
  memcpy(d, s, n);
}

void own_node(void) {
  struct object o, p;
  o.kind = 1;
  o.node = new_node();
  copy((char *)&p, (const char *)&o, sizeof(o));
  p.node->data++; // NORACE
  free(p.node);
}

void *t_fun(void *arg) {
  own_node();
  pthread_mutex_lock(&A);
  memcpy(first->name, "one", 4); // NORACE
  x.node->data++; // NORACE
  in.head->data++; // NORACE
  pthread_mutex_unlock(&A);
  return NULL;
}

int main(void) {
  pthread_t id;
  first = new_node();
  second = new_node();
  x.node = new_node();
  y.node = new_node();
  set_tag((struct header *)&x, tag);
  set_tag((struct header *)&y, tag);
  set_name(&in, "in", 3);
  set_name(&out, "out", 4);

  pthread_create(&id, NULL, t_fun, NULL);
  own_node();
  pthread_mutex_lock(&B);
  memcpy(second->name, "two", 4); // NORACE
  y.node->data++; // NORACE
  out.head->data++; // NORACE
  pthread_mutex_unlock(&B);
  pthread_join(id, NULL);
  return 0;
}
