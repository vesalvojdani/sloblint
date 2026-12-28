// A condition on several integers that are read as one wider integer does not give the first of them the value of that integer.
// The accesses through pointers to other types need gcc -fno-strict-aliasing.
#include <goblint.h>

struct s {
  int a;
  int b;
};

struct flags {
  _Bool ready;
  _Bool done;
};

int words[4];

int main(void) {
  int r; // rand
  struct s x = {5, 7};
  long long *p = (long long *)&x.a;
  if (*p != 5)
    __goblint_check(1); // reachable
  if (*p == 0)
    __goblint_check(x.a == 5); // not reached, but Goblint does not know this
  __goblint_check(x.a == 5);

  struct flags f = {r != 0, 1};
  short *q = (short *)&f.ready;
  if (*q != 0)
    __goblint_check(f.ready == 1); // UNKNOWN!

  void **slot = (void **)&words[2];
  while (*slot)
    slot = *slot;
  __goblint_check(1); // reachable
  return 0;
}
