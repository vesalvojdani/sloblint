// The first field of a struct gets the lowest bytes of a pointer that is written there.
#include <stdlib.h>
#include <goblint.h>

_Alignas(65536) int g; // the lowest two bytes of its address are 0

struct s {
  unsigned short a;
  unsigned short rest[7];
};

int main(void) {
  struct s s;
  struct s *p = &s;
  *(int **)&p->a = &g;
  __goblint_check(p->a != 0); // UNKNOWN! (it is 0)
  int r;
  if (p->a)
    r = 1;
  else
    r = 2;
  __goblint_check(r == 1); // UNKNOWN! (it is 2)
  return 0;
}
