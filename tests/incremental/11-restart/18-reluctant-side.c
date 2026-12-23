#include <goblint.h>

int g = 0;

void set(int i) __attribute__((goblint_context("base.no-int"))); // all calls are analyzed together
void set(int i) {
  g = i;
}

void init(void) {
  g = 2;
}

void f(void) {
  init();
}

int main(void) {
  f();
  set(1);
  __goblint_check(g <= 2);
  return 0;
}
