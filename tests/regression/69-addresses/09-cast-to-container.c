// A pointer to the first member of a struct, converted back to a pointer to the struct (C11, 6.7.2.1p15).
// The struct need not be at the start of the object that contains it.
#include <pthread.h>
#include <stdlib.h>
#include <goblint.h>

struct base { int x; };
struct derived { struct base base; int y; int z; };
struct outer { int o; struct derived d; struct derived arr[2]; struct { struct derived d; int w; } n; };
struct hcd { int state; unsigned long priv[]; };

struct outer g;
struct hcd *hcd;
struct derived *array;

void set(struct base *b, int y) { ((struct derived *)b)->y = y; }

void *worker(void *arg) {
  struct derived *d = (struct derived *)&g.d.base;
  d->y = 5; // RACE!
  d->z = 5; // NORACE
  struct outer *private = (struct outer *)hcd->priv;
  ((struct derived *)&private->d.base)->y = 5; // RACE!
  ((struct derived *)&array[1].base)->y = 5; // RACE!
  ((volatile struct derived *)&g.n.d.base)->y = 5; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;

  struct derived *d = (struct derived *)&g.d.base;
  __goblint_check(d == &g.d);
  d->y = 1;
  __goblint_check(g.d.y == 1);
  __goblint_check(g.d.base.x == 0);
  set(&g.d.base, 2);
  __goblint_check(g.d.y == 2);

  // from a scalar two levels down
  ((struct derived *)&g.d.base.x)->y = 3;
  __goblint_check(g.d.y == 3);

  // an element of an array, and a first member of a first member
  set(&g.arr[1].base, 4);
  __goblint_check(g.arr[1].y == 0); // UNKNOWN!
  set(&g.n.d.base, 5);
  __goblint_check(g.n.d.y == 5);
  __goblint_check(g.n.w == 0);
  __goblint_check(((const struct derived *)&g.n.d.base)->y == 5);

  hcd = malloc(sizeof(struct hcd) + sizeof(struct outer));
  array = malloc(4 * sizeof(struct derived));
  pthread_create(&id, NULL, worker, NULL);
  g.d.y = 6; // RACE!
  ((struct outer *)hcd->priv)->d.y = 6; // RACE!
  array[1].y = 6; // RACE!
  g.n.d.y = 6; // RACE!
  pthread_join(id, NULL);
  return 0;
}
