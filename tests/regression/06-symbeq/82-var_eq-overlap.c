// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct s {
  int x, y;
  union {
    struct { int i, j; } p;
    int a[2];
    float f;
  } u;
};

int main(void) {
  int r = __VERIFIER_nondet_int();
  int c = __VERIFIER_nondet_int() & 1; // 0, otherwise the program goes out of bounds

  struct s v;
  v.x = r;
  v.u.p.j = r;
  v.u.a[1] = 0;
  __goblint_check(v.u.p.j == r); // UNKNOWN!
  __goblint_check(v.x == r);

  v.u.p.i = r;
  v.u.f = 2.5f;
  __goblint_check(v.u.p.i == r); // UNKNOWN!
  __goblint_check(v.x == r);

  v.y = r;
  struct s *p = &v;
  p[c].y = 0;
  __goblint_check(v.y == r); // UNKNOWN!
  __goblint_check(v.x == r); // TODO (different field)

  int k = r;
  int *q = &k;
  q[c] = 0;
  __goblint_check(k == r); // UNKNOWN!

  int a[2];
  int (*row)[2] = &a;
  int i = 1;
  a[i] = r;
  row[c][0] = 0; // a[0]
  row[c][1] = 0; // a[1]
  __goblint_check(a[i] == r); // UNKNOWN!

  a[i] = r;
  char *bytes = (char *) a;
  bytes[4 + c] = 1;
  __goblint_check(a[i] == r); // UNKNOWN!
  return 0;
}
