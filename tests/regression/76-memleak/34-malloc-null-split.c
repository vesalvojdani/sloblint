// PARAM: --set ana.activated[+] memLeak
// Without sem.malloc.fail, memLeak assumes that an allocation does not return the null pointer, also if the size may be zero.
#include <stdlib.h>
#include <goblint.h>

int main(int argc, char **argv) {
  size_t n = argc - 1; // may be zero

  int *m = malloc(n); // WARN (assumption)
  if (m == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
  } else {
    free(m);
  }

  int *z = malloc(0); // WARN (assumption)
  if (z == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
  } else {
    free(z);
  }

  int *p = malloc(sizeof(int)); // WARN (assumption)
  if (p == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
    return 1;
  }
  free(p);
  return 0;
}
