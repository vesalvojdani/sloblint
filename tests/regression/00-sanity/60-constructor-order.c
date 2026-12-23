// Constructors run by increasing priority, those without a priority last, and in the order of their definitions otherwise.
#include <goblint.h>

int x, y, z;

__attribute__((constructor)) void x1(void) { x = 1; }
__attribute__((constructor)) void x2(void) { x = 2; }

__attribute__((constructor(101))) void y1(void) { y = 1; }
__attribute__((constructor(100 + 2))) void y2(void) { y = 2; }

__attribute__((constructor)) void z3(void) { z = 3; }
__attribute__((constructor(102))) void z2(void) { z = z == 1 ? 2 : 0; }
__attribute__((constructor(101))) void z1(void) { z = 1; }

int main(void) {
  __goblint_check(x == 2);
  __goblint_check(y == 2);
  __goblint_check(z == 3);
  return 0;
}
