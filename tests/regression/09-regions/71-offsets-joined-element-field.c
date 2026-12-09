// PARAM: --set ana.activated[+] region --enable exp.region-offsets --enable ana.sv-comp.functions
// NOCRASH
// p points to one of two array elements; the region of &p->cell is derived
// from the join of their regions.
#include <goblint.h>
extern int __VERIFIER_nondet_int(void);

struct cell { int value; };
struct item { struct cell cell; };
struct item items[2];
struct cell *result;

int main(void) {
  struct item *p;
  if (__VERIFIER_nondet_int())
    p = &items[0];
  else
    p = &items[1];
  struct cell *q = &p->cell;
  result = q;
  __goblint_check(result == &items[1].cell); // UNKNOWN
  return 0;
}
