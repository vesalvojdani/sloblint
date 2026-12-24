// PARAM: --set ana.activated[+] region
// memcpy copies a pointer into a number, and at least one of its arguments is a pointer to characters.
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct node { int data; };
typedef unsigned char bytes[sizeof(void *)];
struct msg {
  int kind;
  unsigned char payload[sizeof(void *)];
};
struct pair {
  long kind;
  struct node *node;
};

struct node *by_integer, *by_array, *by_buffer, *by_message, *by_step;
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
  by_integer->data++; // RACE!
  by_array->data++; // RACE!
  by_buffer->data++; // RACE!
  by_message->data++; // RACE!
  by_step->data++; // RACE!
  pthread_mutex_unlock(&A);
  return NULL;
}

void put(struct msg *m, const char *s, size_t n) {
  memcpy(m->payload, s, n);
}

uintptr_t take(const struct msg *m) {
  uintptr_t v;
  memcpy(&v, m->payload, sizeof(v));
  return v;
}

int main(void) {
  struct node *p = new_node(), *q = new_node(), *r = new_node(), *s = new_node(), *t = new_node();
  const char *of_p = (const char *)&p, *of_r = (const char *)&r;
  const bytes *of_q = (const bytes *)&q;
  char buffer[sizeof(void *)];
  struct msg m;
  struct pair pair = {1, t};
  const char *of_kind = (const char *)&pair.kind;
  uintptr_t v, w, x, y;
  pthread_t id;

  memcpy(&v, of_p, sizeof(v));
  by_integer = (struct node *)v;

  memcpy(&w, of_q, sizeof(w));
  by_array = (struct node *)w;

  memcpy(buffer, of_r, sizeof(buffer));
  memcpy(&x, buffer, sizeof(x));
  by_buffer = (struct node *)x;

  put(&m, (const char *)&s, sizeof(s));
  by_message = (struct node *)take(&m);

  memcpy(&y, of_kind + sizeof(pair.kind), sizeof(y));
  by_step = (struct node *)y;

  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&B);
  p->data++; // RACE!
  q->data++; // RACE!
  r->data++; // RACE!
  s->data++; // RACE!
  t->data++; // RACE!
  pthread_mutex_unlock(&B);
  pthread_join(id, NULL);
  return 0;
}
