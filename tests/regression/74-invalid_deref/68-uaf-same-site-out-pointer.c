// PARAM: --set ana.activated[+] useAfterFree
// The inner call of f stores its block in main's q, which the outer call cannot reach when it allocates from the same site.
#include <stdlib.h>

int **out, *keep;

void f(int n) {
  if (n > 0)
    f(n - 1);
  int *p = malloc(sizeof(int));
  if (n == 0) {
    *out = p;
    free(p);
    out = NULL;
  } else
    keep = p;
}

int main(void) {
  int *q;
  out = &q;
  f(1);
  *q = 1; // WARN
  return 0;
}
