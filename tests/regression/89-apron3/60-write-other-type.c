// SKIP PARAM: --set ana.activated[+] apron --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct s {
  int x;
};

int g = 1;

void set(int *p) {
  p[0] = 2;
}

int main(void) {
  int i = 1;
  int j = 1;
  set(&i);
  __goblint_check(i == 2);
  __goblint_check(j == 1);

  set(&g);
  __goblint_check(g == 2);

  int k = 1;
  int c = __VERIFIER_nondet_int() & 1; // 0, otherwise the program goes out of bounds
  int *p = &k;
  p[c] = 2;
  __goblint_check(k == 1); // UNKNOWN!
  __goblint_check(j == 1);

  int x = __VERIFIER_nondet_int();
  int y = x;
  __goblint_check(x == y);
  p = &y;
  p[c] = 5;
  __goblint_check(x == y); // UNKNOWN!

  y = x;
  struct s *s = (struct s *) &y;
  s->x = 5;
  __goblint_check(x == y); // UNKNOWN!

  y = x;
  unsigned int *u = (unsigned int *) &y;
  *u = 4294967295U;
  __goblint_check(1); // reachable
  __goblint_check(x == y); // UNKNOWN!

  int m = 1;
  char *q = (char *) &m;
  q[1] = 1; // m is 257
  __goblint_check(m == 1); // UNKNOWN!
  return 0;
}
