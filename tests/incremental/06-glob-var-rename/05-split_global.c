#include <goblint.h>

int foo;

void set(void) {
  foo = 1;
}

int main() {
  foo = 2;
  set();
  __goblint_check(foo == 1);
  return 0;
}
