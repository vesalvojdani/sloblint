// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
#include <stdlib.h>
#include <string.h>
extern int __VERIFIER_nondet_int();

struct s {
  int n;
  int d[3];
};

int compare(const void *p, const void *q) {
  return *(const int *) p - *(const int *) q;
}

int main(void) {
  int r = __VERIFIER_nondet_int() & 1;
  int zeros[2] = {0, 0};

  int a[3];
  int b[2];
  int i = 1;
  a[i] = r;
  b[i] = r;
  __goblint_check(a[i] == r);
  memset(a, 0, sizeof(a));
  __goblint_check(a[i] == r); // UNKNOWN!
  __goblint_check(b[i] == r); // other array

  i = 2;
  a[i] = r;
  memcpy(&a[1], zeros, sizeof(zeros)); // not from the first element
  __goblint_check(a[i] == r); // UNKNOWN!

  a[i] = r;
  a[0] = abs(r); // the result is written to one element only
  __goblint_check(a[i] == r);

  i = 1;
  a[i] = r;
  *(div_t *) a = div(7, 7); // the result is larger than an element
  __goblint_check(a[i] == r); // UNKNOWN!

  struct s v[2];
  int j = 1;
  v[j].n = r;
  v[j].d[i] = r;
  memset(v[j].d, 0, sizeof(v[j].d));
  __goblint_check(v[j].d[i] == r); // UNKNOWN!
  __goblint_check(v[j].n == r); // TODO (memset may write beyond the field)

  int c[3] = {3, 2, 1};
  qsort(c, 3, sizeof(int), compare);
  __goblint_check(c[2] == 1); // UNKNOWN!
  return 0;
}
