// The called function pointer is one known function or has an unknown value.
// The unknown value may be any function whose address is taken and that the call can reach.
#include <pthread.h>
#include <stdlib.h>
#include <goblint.h>

struct settings { int *name; long size; };
struct thread { void (*run)(struct thread *); };

int called, other_called, two_args, returns_nothing, never_taken;

void *plain(size_t n) { return malloc(n); }
void *(*allocate)(size_t) = plain;

void body(struct thread *t) {
  called = 1; // RACE!
}
void other(struct thread *t) {
  other_called = 1; // RACE!
}
void two(struct thread *t, int i) {
  two_args = 1; // NORACE
}
void direct(struct thread *t) {
  never_taken = 1; // NORACE
}

struct thread fixed = { other };
void (*volatile pair)(struct thread *, int) = two;

void *start(void *arg) {
  struct thread *t = arg;
  void (*f)(struct thread *) = rand() ? fixed.run : t->run;
  f(t);
  return NULL;
}

int main(void) {
  pthread_t id;
  struct settings *s = allocate(sizeof(*s));
  struct thread *t = allocate(sizeof(*t));
  if (!s || !t)
    return 0;
  s->size = 1;
  t->run = body;
  direct(t);
  pair(t, 1);
  pthread_create(&id, NULL, start, t);
  called = 2; // RACE!
  other_called = 2; // RACE!
  two_args = 2; // NORACE
  never_taken = 2; // NORACE
  pthread_join(id, NULL);
  return 0;
}
