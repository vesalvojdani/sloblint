// Loops over lists that end with NULL, as in llist_for_each_entry of older Linux kernels.
// The item of the node after the last one is computed from NULL, so it is not NULL, but the address of its node is NULL again.
#include <pthread.h>
#include <stddef.h>

struct node {
  struct node *next;
};

struct item {
  long id;
  struct node node;
  char data[5000];
  struct node far_node;
};

#define entry(ptr, member) ((struct item *)((char *)(ptr) - offsetof(struct item, member)))
#define for_each_entry(pos, head, member) \
  for (pos = entry(head, member); &pos->member != NULL; pos = entry(pos->member.next, member))

struct item last;
struct item first = {.node = {&last.node}, .far_node = {&last.far_node}};
struct node *list = &first.node;
struct node *far_list = &first.far_node;
struct node *empty_list = NULL;
struct node *maybe_empty_list; // NULL or &first.node
int after_loop, after_far_loop, after_empty, after_maybe_empty;

void *loop_fun(void *arg) {
  struct item *pos;
  for_each_entry(pos, list, node)
    ;
  after_loop = 1; // RACE!
  return NULL;
}

void *far_loop_fun(void *arg) {
  struct item *pos;
  for_each_entry(pos, far_list, far_node)
    ;
  after_far_loop = 1; // RACE!
  return NULL;
}

void *empty_fun(void *arg) {
  struct item *pos = entry(empty_list, node);
  if (&pos->node == NULL)
    after_empty = 1; // RACE!
  return NULL;
}

void *maybe_empty_fun(void *arg) {
  struct item *pos = entry(maybe_empty_list, node);
  if (&pos->node == NULL)
    after_maybe_empty = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  int r; // rand
  if (r)
    maybe_empty_list = &first.node;
  pthread_create(&id, NULL, loop_fun, NULL);
  pthread_create(&id, NULL, far_loop_fun, NULL);
  pthread_create(&id, NULL, empty_fun, NULL);
  pthread_create(&id, NULL, maybe_empty_fun, NULL);
  after_loop = 2; // RACE!
  after_far_loop = 2; // RACE!
  after_empty = 2; // RACE!
  after_maybe_empty = 2; // RACE!
  return 0;
}
