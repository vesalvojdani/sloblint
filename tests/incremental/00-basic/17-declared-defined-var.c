#include <goblint.h>

extern int a;
int b;

int main(void) {
  b = 1;
  a = 2;
  __goblint_check(b == 1);
  return 0;
}
