// PARAM: --enable ana.int.interval
// expRelation must not decide comparisons of x with x + c if x + c may overflow or wrap around.
#include <goblint.h>

extern unsigned int any_unsigned;
extern int any_int;

int main(void) {
  unsigned int u = any_unsigned;
  __goblint_check(u + 1 < u); // UNKNOWN!
  __goblint_check(u < u - 1); // UNKNOWN!

  int x = any_int;
  __goblint_check(x + 1 < x); // UNKNOWN!
  __goblint_check(x < x - 1); // UNKNOWN!
  __goblint_check(x < x + (-1)); // UNKNOWN!
  __goblint_check(x - (-1) < x); // UNKNOWN!

  if (u < 1000)
    __goblint_check(!(u + 1 < u)); // in range
  if (u > 1000)
    __goblint_check(!(u < u - 1)); // in range
  if (x < 1000)
    __goblint_check(!(x + 1 < x)); // in range
  if (x > -1000)
    __goblint_check(!(x < x - 1)); // in range
  return 0;
}
