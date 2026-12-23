// PARAM: --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 2
// Like 31, for the elements of an array.
#include <goblint.h>
#include <stddef.h>

struct slot {
  char name[8];
  int *n;
};

struct slot tab[2];
int g;

void copy(char *d, const char *s, size_t n) {
  while (n--)
    *d++ = *s++;
}

int main() {
  tab[0].n = &g;
  copy((char *) &tab[1], (char *) &tab[0], sizeof(tab[0]));
  __goblint_check(tab[1].n == 0); // UNKNOWN! (it is &g)
  return 0;
}
