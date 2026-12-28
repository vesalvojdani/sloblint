// SKIP PARAM: --set ana.activated[+] apron
// The actual of f is a caller local that f writes through a global pointer, so it must not be substituted for the formal on return.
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
