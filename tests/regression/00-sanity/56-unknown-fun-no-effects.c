// PARAM: --disable sem.unknown_function.pointer
// A function without definition that a function pointer with unknown value may point to only returns an unknown value.
#include <stdlib.h>
#include <goblint.h>

struct settings { int *name; long size; };
struct op { int (*run)(int *); int (*count)(void); };

int set, untouched;

void *plain(size_t n) { return malloc(n); }
void *(*allocate)(size_t) = plain;

int run(int *p) { set = 1; *p = 1; return 5; }

int main(void) {
  int local = 0, other = 0, r = 0;
  struct settings *s = allocate(sizeof(*s));
  struct op *o = allocate(sizeof(*o));
  if (!s || !o)
    return 0;
  s->size = 1;
  o->run = run;
  r = o->run(&local);
  __goblint_check(set == 0); // UNKNOWN!
  __goblint_check(local == 0); // UNKNOWN!
  __goblint_check(r == 5); // UNKNOWN
  __goblint_check(untouched == 0);

  r = 0;
  if (rand())
    r = o->count(); // no function of the program has this type
  __goblint_check(r == 0); // UNKNOWN!
  __goblint_check(other == 0);
  return 0;
}
