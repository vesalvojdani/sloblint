// SKIP PARAM: --set ana.activated[+] apron
// The address of an escaped local is not a read of it: it must not be replaced by the address of the temporary copy.
#include <goblint.h>

int *b;

int main(void) {
  int g = 8;
  b = &g;
  __goblint_check(b == &g);
  __goblint_check(b != 0);
  __goblint_check(1); // reachable
  return 0;
}
