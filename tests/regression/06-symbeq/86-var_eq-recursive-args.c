// PARAM: --set ana.activated[+] var_eq --enable ana.sv-comp.functions
#include <goblint.h>
extern int __VERIFIER_nondet_int();

struct node {
  struct node *next;
};

void swap(int a, int b, int n) {
  if (n)
    swap(b, a, 0);
  else
    __goblint_check(a == b); // UNKNOWN!
}

void next(struct node *p, int n) {
  if (n)
    next(p->next, 0);
  else
    __goblint_check(p == p->next); // UNKNOWN!
}

void outer(int *p, int n) {
  int k = 5;
  if (n)
    outer(&k, 0);
  else
    __goblint_check(p == &k); // UNKNOWN!
}

void same(int x, int y) {
  __goblint_check(x == y);
}

int main(void) {
  swap(__VERIFIER_nondet_int(), 5, 1);

  struct node n1, n2;
  n1.next = &n2;
  n2.next = &n1;
  next(__VERIFIER_nondet_int() ? &n1 : &n2, 1);

  int k;
  outer(&k, 1);

  int r = __VERIFIER_nondet_int();
  same(r, r);
  return 0;
}
