// Pointer arithmetic by a definite number of bytes that leaves the innermost struct or array of an address.
#include <goblint.h>
#include <stddef.h>

#define container_of(ptr, type, member) ((type *)((char *)(ptr) - offsetof(type, member)))

struct inner { int x; int y; };
struct middle { int m; struct inner in; struct inner arr[3]; };
struct outer { int o; struct middle mid; int last; };

struct outer g;
struct outer os[4];

int main() {
  int i;
  g.o = 1;
  g.mid.m = 2;
  g.mid.in.x = 3;
  g.mid.in.y = 4;
  g.mid.arr[1].y = 5;
  g.last = 6;

  // from a nested struct to each struct that contains it
  struct inner *in = &g.mid.in;
  struct outer *o1 = container_of(in, struct outer, mid.in);
  __goblint_check(o1 == &g);
  __goblint_check(o1->o == 1);
  __goblint_check(o1->last == 6);
  struct middle *m1 = container_of(in, struct middle, in);
  __goblint_check(m1 == &g.mid);
  __goblint_check(m1->m == 2);

  // from a scalar two levels down, and back down to a sibling
  int *y = &g.mid.in.y;
  __goblint_check(container_of(y, struct outer, mid.in.y) == &g);
  __goblint_check(*(int *)((char *)y - sizeof(int)) == 3);
  __goblint_check(*(int *)((char *)y - offsetof(struct outer, mid.in.y) + offsetof(struct outer, last)) == 6);

  // from the start of an array member, and from another element
  __goblint_check(container_of(&g.mid.arr[0], struct outer, mid.arr) == &g);
  struct inner *e = &g.mid.arr[1];
  __goblint_check(container_of(e, struct outer, mid.arr[1]) == &g);
  __goblint_check(container_of(&e->y, struct outer, mid.arr[1].y) == &g);
  __goblint_check(container_of(&e->y, struct inner, y) == e);

  // a write through the container reaches the field
  container_of(in, struct outer, mid.in)->last = 7;
  __goblint_check(g.last == 7);
  __goblint_check(g.mid.in.x == 3);

  // from a member of an array element to the element
  if (0 <= i && i < 4) {
    struct outer *o2 = container_of(&os[i].mid.in, struct outer, mid.in);
    __goblint_check(o2 == &os[i]); // TODO: the index is unknown
    o2->last = 8;
    __goblint_check(os[i].o == 0);
  }

  // from a first member, also of a first member
  struct first { struct { struct inner in; int z; } a; int b; } f;
  f.b = 9;
  __goblint_check(container_of(&f.a.in, struct first, a.in)->b == 9);
  __goblint_check(container_of(&f.a.in.x, struct first, a.in.x)->b == 9);

  // two steps in bytes stay in the array
  char *p = (char *)g.mid.arr;
  p = p + 4;
  p = p + 8;
  *(int *)p = 10; // g.mid.arr[1].y
  __goblint_check(g.mid.arr[1].y == 5); // UNKNOWN!
  __goblint_check(g.last == 7);

  // and back down
  p = (char *)&g.mid.arr[2];
  p = p - 4;
  p = p - 4;
  *(int *)p = 11; // g.mid.arr[1].x
  __goblint_check(g.mid.arr[1].x == 0); // UNKNOWN!
  __goblint_check(g.mid.in.y == 4);

  // a position inside a scalar starts no member
  char *c = (char *)&g.mid.in + 1 - offsetof(struct outer, mid.in);
  __goblint_check(c != (char *)&g); // TODO: such a position has no offset
  return 0;
}
