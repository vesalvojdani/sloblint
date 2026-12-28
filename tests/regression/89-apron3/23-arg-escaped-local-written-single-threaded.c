// SKIP PARAM: --set ana.activated[+] apron --enable exp.single-threaded
// As 21-arg-escaped-local-written, with exp.single-threaded.
#include <goblint.h>

int *gp;

int f(int n) { *gp = 7; return n; }

int main(void) {
  int local = 0;
  gp = &local;
  int r = f(local);
  __goblint_check(r == 0);
  __goblint_check(local == 7);
  __goblint_check(r != local);
  return 0;
}
