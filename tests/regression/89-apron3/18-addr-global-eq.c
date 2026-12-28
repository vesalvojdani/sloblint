// SKIP PARAM: --set ana.activated[+] apron --enable ana.int.interval
// The address of a global is not a read of the global: it must not be replaced by the address of the temporary copy.
#include <goblint.h>

int answer;
int other;

int main(void) {
  void *p = &answer;
  __goblint_check(p == &answer);
  __goblint_check(p != &other);

  int top;
  void *q = top ? &answer : &other;
  __goblint_check(q == &answer); // UNKNOWN!
  __goblint_check(q != &answer); // UNKNOWN!
  __goblint_check(1); // reachable
  return 0;
}
