// SKIP: the solver does not reach a fixpoint for this version, see the cram test
#include <goblint.h>
#include <stdlib.h>

int g = 0;

void publish(int a) {
  int k = a > 7 ? 2 : 1;
  while (rand()) {
    if (k < 2) k++;
  }
  g = k;
}

void loop(void) {
  int x = 0, prev = 0;
  while (rand()) {
    __goblint_check(prev <= 2); // UNKNOWN! 42 in the second call
    if (x > 5) publish(x);
    x = x < 7 ? x + 1 : 7;
    prev = g;
  }
}

int main(void) {
  loop();
  g = 42;
  loop();
  return 0;
}
