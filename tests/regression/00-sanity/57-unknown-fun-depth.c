// NOTIMEOUT
// The function that may be called through the pointer with unknown value is also the calling function, and numbers increase along these calls.
#include <stdlib.h>
#include <goblint.h>

struct settings { int *name; long size; };
struct state { int depth; };
struct op { int (*run)(struct op *, int, struct state); };

void *plain(size_t n) { return malloc(n); }
void *(*allocate)(size_t) = plain;

int calls;

int leaf(struct op *o, int depth, struct state state) { return depth + state.depth; }
int wrap(struct op *o, int depth, struct state state) {
  calls++;
  state.depth++;
  return o->run(o, depth + 1, state);
}

struct op fixed = { wrap };

int main(void) {
  struct settings *s = allocate(sizeof(*s));
  struct op *o = allocate(sizeof(*o));
  struct state state = { 0 };
  if (!s || !o)
    return 0;
  s->size = 1;
  o->run = leaf;
  int depth = fixed.run(o, 0, state);
  __goblint_check(depth == 0); // UNKNOWN!
  __goblint_check(calls == 1); // UNKNOWN!
  return 0;
}
