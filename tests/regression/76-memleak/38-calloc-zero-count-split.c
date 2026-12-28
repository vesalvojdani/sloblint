// PARAM: --set ana.activated[+] memLeak
// Without sem.malloc.fail, memLeak assumes that calloc does not return the null pointer, also if its count may be zero.
#include <stdlib.h>
#include <goblint.h>

int main(int argc, char **argv) {
  size_t n = argc - 1; // may be zero

  int *a = calloc(0, sizeof(int)); // WARN (assumption)
  if (a == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
  } else {
    free(a);
  }

  int *c = calloc(n, sizeof(int)); // WARN (assumption)
  if (c == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
  } else {
    free(c);
  }

  int *d = calloc(2, sizeof(int)); // WARN (assumption)
  if (d == 0) {
    __goblint_check(0); // NOWARN (unreachable under the assumption)
    return 1;
  }
  free(d);
  return 0;
}
