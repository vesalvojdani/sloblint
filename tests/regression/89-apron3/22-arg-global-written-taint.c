// SKIP PARAM: --set ana.activated[+] apron --set ana.activated[+] taintPartialContexts
// As 20-arg-global-written, with the taint analysis: the actual of f is a global that f writes, so it must not be substituted for the formal on return.
#include <goblint.h>

int g = 0;

int f(int n) { g = 7; return n; }

int id(int n) { return n; }

int main(void) {
  int r = f(g);
  __goblint_check(r == 0);
  __goblint_check(g == 7);
  __goblint_check(r != 7);

  int s = id(g); // id does not write g: the substitution remains valid
  __goblint_check(s == g);
  return 0;
}
