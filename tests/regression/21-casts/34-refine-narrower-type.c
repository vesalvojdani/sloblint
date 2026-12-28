// PARAM: --enable ana.int.interval
// A condition on the first byte of an integer does not give the integer the value of this byte.
#include <goblint.h>

int main(void) {
  int r; // rand
  int v = r;
  unsigned char *c = (unsigned char *)&v;
  if (*c == 5)
    __goblint_check(v == 5); // UNKNOWN! (for example 261)
  if (*(unsigned char *)&v)
    __goblint_check(v < 256); // UNKNOWN! (for example 257)
  if (*c < 5 && v == 256)
    __goblint_check(1); // reachable

  // the byte has the value of an integer that fits into it
  if (v >= 0 && v < 100) {
    if (*c == 5)
      __goblint_check(v == 5);
  }
  return 0;
}
