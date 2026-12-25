// PARAM: --set sem.null-pointer.dereference assume_top
// It is not assumed that no object is at NULL, so NULL plus an offset may be the address of any object.
// But NULL plus 0 is NULL, and so is NULL minus an offset plus the same offset.
#include <pthread.h>
#include <stddef.h>
#include <goblint.h>

struct s {
  int first;
  int second;
} obj;

struct s *p; // NULL or &obj

struct node {
  struct node *next;
};

struct item {
  long id;
  struct node node;
} last, first = {.node = {&last.node}};

struct node *list = &first.node;
int after_loop;

#define entry(ptr) ((struct item *)((char *)(ptr) - offsetof(struct item, node)))

void *t_fun(void *arg) {
  struct s *s = p;
  int *q = &s->second;
  *q = 1; // RACE!
  return NULL;
}

void *loop_fun(void *arg) {
  struct item *pos;
  for (pos = entry(list); &pos->node != NULL; pos = entry(pos->node.next))
    ;
  after_loop = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  int r; // rand
  int i = 0;
  int *q = (r ? &obj.first : NULL) + i;
  if (q == NULL) {
    __goblint_check(1); // reachable
  }
  if (r)
    p = &obj;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_create(&id, NULL, loop_fun, NULL);
  obj.second = 2; // RACE!
  after_loop = 2; // RACE!
  return 0;
}
