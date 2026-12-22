// PARAM: --disable sem.unknown_function.invalidate.globals
// Effects of the functions that a call through a function pointer with unknown value may reach.
#include <stdlib.h>
#include <goblint.h>

struct settings { int *name; long size; };
struct op { int (*run)(int *, double); };

int set, unrelated, by_void, by_class;

void *plain(size_t n) { return malloc(n); }
void *(*allocate)(size_t) = plain;

int run(int *p, double d) { set = 1; *p = 1; return 5; }
void no_result(int *p, double d) { by_void = 1; }
int other_class(int *p, struct settings s) { by_class = 1; return 0; }
int one_arg(int *p) { unrelated = 1; return 0; }

void *taken[] = { no_result, other_class, one_arg };

int main(void) {
  int local = 0, untouched = 0;
  struct settings *s = allocate(sizeof(*s));
  struct op *o = allocate(sizeof(*o));
  if (!s || !o)
    return 0;
  s->size = 1;
  o->run = run;
  int r = o->run(&local, 1.0);
  __goblint_check(set == 0); // UNKNOWN!
  __goblint_check(local == 0); // UNKNOWN!
  __goblint_check(r == 5); // UNKNOWN!
  __goblint_check(untouched == 0);
  __goblint_check(by_void == 0); // the call uses the result
  __goblint_check(by_class == 0); // a structure is not passed as a floating-point number
  __goblint_check(unrelated == 0); // another number of arguments
  return 0;
}
