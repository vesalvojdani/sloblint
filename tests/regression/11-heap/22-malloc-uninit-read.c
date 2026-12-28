// Memory from malloc has an unknown value until the program writes it.
// This must not disappear when it is joined with a value read through another pointer.
#include <stdlib.h>
#include <goblint.h>

typedef struct { int *p; int x; } task_t;
int g;

int main(void) {
  task_t *a = malloc(sizeof(task_t));
  a->p = &g;
  a->x = 0;
  task_t *b = malloc(sizeof(task_t));
  b->x = 0;
  // b->p is never written.
  task_t *c = calloc(1, sizeof(task_t));

  int r;
  task_t *t = r ? a : b;
  *(t->p) = 1; // WARN (May dereference NULL pointer)
  int *q = t->p;
  __goblint_check(q == &g); // UNKNOWN!
  task_t copy = *t;
  __goblint_check(copy.p == &g); // UNKNOWN!
  __goblint_check(copy.x == 0);
  int *i = malloc(sizeof(int)), *j = malloc(sizeof(int));
  *i = 1;
  int *k = r ? i : j;
  __goblint_check(*k == 1); // UNKNOWN!

  *(b->p) = 2; // WARN (May dereference NULL pointer)
  *(b->p + 1) = 5; // WARN (May dereference NULL pointer)
  int *s = b->p;
  *s = 3; // WARN (May dereference NULL pointer)

  *(a->p) = 4; // NOWARN
  __goblint_check(t->x == 0); // both fields were written
  __goblint_check(c->p == 0); // calloc initializes the memory
  return 0;
}
