// PARAM: --enable ana.int.interval
// A write through a pointer to another struct type changes only the members that it overlaps, also in a nested struct and in an allocated array.
#include <goblint.h>
#include <stdlib.h>

struct event { int kind; void (*callback)(void); long data; };
struct worker { long id; struct event event; };
struct connection { long number[3]; int left; };

int called;

void callback(void) {
  called = 1;
  __goblint_check(1); // reachable
}

int main() {
  struct worker *w = malloc(sizeof(struct worker));
  w->id = 1;
  w->event.kind = 2;
  w->event.callback = callback;
  w->event.data = 3;
  ((struct connection *)w)->left = 4; // four bytes of w->event.data
  __goblint_check(w->id == 1);
  __goblint_check(w->event.kind == 2);
  __goblint_check(w->event.callback == callback);
  __goblint_check(w->event.data == 3); // UNKNOWN! (it is 4 on a little-endian machine)

  struct worker *a = calloc(4, sizeof(struct worker));
  a[1].event.callback = callback;
  ((struct connection *)&a[1])->left = 4;
  __goblint_check(a[1].id == 0);
  __goblint_check(a[1].event.kind == 0);
  __goblint_check(a[1].event.data == 0); // UNKNOWN!
  a[1].event.callback();
  __goblint_check(called); // the call is not lost
  return 0;
}
