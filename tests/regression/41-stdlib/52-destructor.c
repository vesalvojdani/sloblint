// Destructors run when main returns or exit is called.
#include <stdlib.h>
#include <goblint.h>

int x;

__attribute__((destructor)) void fini(void) {
  __goblint_check(1); // reachable
  __goblint_check(x == 0); // UNKNOWN!
}

void quit(void) {
  x = 1;
  exit(0);
}

int main(void) {
  if (rand())
    quit();
  return 0;
}
