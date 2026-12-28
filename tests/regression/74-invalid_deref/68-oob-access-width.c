// PARAM: --set ana.activated[+] memOutOfBounds --enable ana.int.interval
// The offset of a member and the size of the access count, and a pointer into a block keeps the type that its index counts.
#include <stdlib.h>
#include <string.h>

struct s { int a; long b; char c; };

int main(void) {
  char *m = malloc(20);
  if (!m)
    return 0;
  *(int *)(m + 16) = 1; // NOWARN
  *(int *)(m + 17) = 1; // WARN
  *(long *)(m + 16) = 1; // WARN

  struct s g[2];
  struct s *p = (struct s *)((char *)g + 24);
  p->a = 1; // NOWARN
  p->c = 1; // NOWARN
  p = (struct s *)((char *)g + 32);
  p->a = 1; // NOWARN
  p->b = 1; // NOWARN
  p->c = 1; // WARN
  p = &g[1];
  char *end = &p->c + 1; // NOWARN

  void *v = malloc(48);
  if (!v)
    return 0;
  int *i = v;
  char *c = v;
  char *q;
  if (rand() % 2)
    q = c + 8;
  else
    q = (char *)(i + 12);
  *q = 1; // WARN
  if (rand() % 2)
    q = c + 8;
  else
    q = (char *)(i + 11);
  *q = 1; // NOWARN
  return 0;
}
