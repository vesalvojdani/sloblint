// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct node {
  struct node *next;
};

int main(void) {
  int a[3] = {1, 2, 0};
  int x = __VERIFIER_nondet_int() & 1; // may be 0
  int y = a[x];
  __goblint_check(y == a[x]);
  x = a[x];
  __goblint_check(x == a[x]); // UNKNOWN!

  struct node n1, n2;
  n1.next = &n2;
  n2.next = &n1;
  struct node *p = __VERIFIER_nondet_int() ? &n1 : &n2;
  struct node *q = p->next;
  __goblint_check(q == p->next);
  p = p->next;
  __goblint_check(p == p->next); // UNKNOWN!

  int b[3] = {0, 7, 8};
  int *i = __VERIFIER_nondet_int() ? &b[0] : &b[1];
  if (*i <= 2) {
    b[*i] = 1; // may write b[0] and i may point to it
    __goblint_check(b[*i] == 1); // UNKNOWN!
  }
  return 0;
}
