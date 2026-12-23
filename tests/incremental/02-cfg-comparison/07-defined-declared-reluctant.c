#include <goblint.h>

int g = 0;
extern void f(void) { }

int main(void) {
  f(); // unchanged, but f is an unknown function in the new version
  __goblint_check(g == 0);
  return 0;
}
