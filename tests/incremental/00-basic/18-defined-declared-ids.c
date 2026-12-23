#include <goblint.h>

int a;
void f(void) { }
int b;

int main(void) {
  b = 1;
  f();
  __goblint_check(b == 1);
  return 0;
}
