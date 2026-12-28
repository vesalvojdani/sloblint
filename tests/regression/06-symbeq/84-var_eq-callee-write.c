// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] taintPartialContexts --enable ana.sv-comp.functions
#include <goblint.h>
#include <string.h>
extern int __VERIFIER_nondet_int();

union u {
  int i;
  float f;
};

void write_member(union u *p) {
  p->f = 2.5f;
}

void write_index(int *p) {
  int i = __VERIFIER_nondet_int() & 1; // may be 1
  p[i] = 0;
}

void clear(int *p) {
  memset(p, 0, 2 * sizeof(int));
}

void read_only(int *p) {
  int x = *p;
}

int main(void) {
  int r = __VERIFIER_nondet_int();
  int i = 1;

  union u v;
  v.i = r;
  write_member(&v);
  __goblint_check(v.i == r); // UNKNOWN!

  int a[2];
  a[i] = r;
  read_only(a);
  __goblint_check(a[i] == r);
  write_index(a);
  __goblint_check(a[i] == r); // UNKNOWN!

  a[i] = r;
  clear(a);
  __goblint_check(a[i] == r); // UNKNOWN!
  return 0;
}
