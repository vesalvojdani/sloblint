// PARAM: --set ana.activated[+] expRelation --set sem.int.signed_overflow assume_none
#include <goblint.h>
#include <stddef.h>

int main() {
  int x;

  // expRelation EvalInt
  __goblint_check(!(x + 1 < x));
  __goblint_check(!(x < x + (-1)));
  __goblint_check(!(x - (-1) < x));
  __goblint_check(!(x < x - 1));
  return 0;
}