// PARAM: --enable sem.malloc.fail
// Elements and members of an object at null are dereferenced: the address is not null, but the access crashes like one at null.
#include <stdlib.h>

struct s {
  int first;
  int second;
};

void set(int *q) {
  *q = 1; // WARN
}

int main(void) {
  int rnd; // rand
  int *a = malloc(10 * sizeof(int));
  a[1] = 1; // WARN
  int i = rnd ? 1 : 2;
  a[i] = 1; // WARN

  int *b = malloc(10 * sizeof(int));
  int *q = b + 2;
  *q = 1; // WARN

  struct s *p = malloc(sizeof(struct s));
  int *r = &p->second;
  if (p != NULL)
    p->second = 1; // NOWARN
  set(r);

  int *c = malloc(10 * sizeof(int));
  if (c == NULL)
    return 1;
  c[1] = 1; // NOWARN
  c[i] = 1; // NOWARN
  q = c + 2;
  *q = 1; // NOWARN

  int *d = NULL;
  if (rnd)
    d[1] = 1; // WARN
  return 0;
}
