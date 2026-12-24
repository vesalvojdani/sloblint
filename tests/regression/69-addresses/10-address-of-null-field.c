// PARAM: --enable sem.malloc.fail
// &p->first does not dereference p, so it is null if p is null. Only an access through p assumes that p is not null.
#include <goblint.h>
#include <stdlib.h>

struct s {
  int first;
  int second;
};

int main(void) {
  struct s *p = malloc(sizeof(struct s));
  int *q = &p->first;
  if (q == NULL) {
    __goblint_check(1); // reachable
    return 1;
  }
  __goblint_check(q != NULL);
  p->first = 1;
  return 0;
}
