// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <string.h>
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct s { int x, y; };

void clear(void *p, int n) {
  char *c = p;
  for (int i = 0; i < n; i++)
    c[i] = 0;
}

int main(void) {
  int r = __VERIFIER_nondet_int();
  struct s v;
  v.y = r;
  __goblint_check(v.y == r);
  memset(&v.x, 0, sizeof(v)); // starts at a member and writes all of v
  __goblint_check(v.y == r); // UNKNOWN!

  v.y = r;
  clear(&v, sizeof(v));
  __goblint_check(v.y == r); // UNKNOWN!

  int a[2] = {1, 2};
  ((char *)a)[4] = 9; // the index does not count elements of a
  __goblint_check(a[1] == 2); // UNKNOWN!

  int m[2][2] = {{1, 2}, {3, 4}};
  int *p = &m[0][0];
  for (int i = 0; i < 4; i++)
    p[i] = 0;
  __goblint_check(m[1][0] == 3); // UNKNOWN!

  // The compiler may use one or two objects for equal literals.
  const char *s = "abc";
  const char *t = "abc";
  __goblint_check(s == t); // UNKNOWN
  t = s;
  __goblint_check(s == t);
  return 0;
}
