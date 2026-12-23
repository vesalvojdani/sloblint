// PARAM: --enable sem.atexit.ignore
#include <goblint.h>

int x;

__attribute__((destructor)) void fini(void) {
  __goblint_check(0); // NOWARN (unreachable)
}

int main(void) {
  x = 1;
  __goblint_check(x == 1);
  return 0;
}
