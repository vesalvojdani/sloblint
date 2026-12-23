// Fields are read and written through a pointer to another struct type.
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <goblint.h>

struct a { int x; int y; };
struct b { int x; int y; };
struct wide { long long xy; };
struct parts { short low; short high; int y; };
struct pair { struct a first; int z; };
struct flat { int x; int y; int z; };
struct tail { int x; int rest[]; };
struct word { int w; };
struct bits { unsigned one : 1; unsigned many : 31; int y; };

struct a g;

int main(void) {
  // The other struct has the same type at the same place.
  struct b *p = (struct b *) &g;
  __goblint_check(p->x == 0);
  p->x = 1;
  __goblint_check(g.x == 1);
  __goblint_check(g.y == 0);
  __goblint_check(p->x == 1);
  g.y = 2;
  __goblint_check(p->y == 2);
  struct b copy = *p;
  __goblint_check(copy.x == 1);
  __goblint_check(copy.y == 2);

  struct sockaddr_in in;
  memset(&in, 0, sizeof(in));
  ((struct sockaddr *) &in)->sa_family = AF_INET;
  __goblint_check(in.sin_family == AF_INET);
  __goblint_check(in.sin_family == 0); // FAIL

  // The other struct has another type at this place.
  struct a l = {0, 0};
  ((struct wide *) &l)->xy = -1;
  __goblint_check(l.x == 0); // UNKNOWN!
  __goblint_check(l.y == 0); // UNKNOWN!
  struct a m = {0, 0};
  ((struct parts *) &m)->high = 1;
  __goblint_check(m.x == 0); // UNKNOWN!
  __goblint_check(m.y == 0);
  struct bits n = {0, 0, 0};
  ((struct a *) &n)->x = -1;
  __goblint_check(n.one == 0); // UNKNOWN!
  __goblint_check(n.many == 0); // UNKNOWN!
  __goblint_check(n.y == 0);

  // A field of the one struct has fields of its own.
  struct pair q = {{0, 0}, 0};
  ((struct flat *) &q)->y = 1;
  __goblint_check(q.first.y == 0); // UNKNOWN!
  __goblint_check(q.z == 0);
  struct flat r = {0, 0, 0};
  ((struct pair *) &r)->first.y = 1;
  __goblint_check(r.y == 0); // UNKNOWN!
  __goblint_check(r.z == 0);

  // The write goes past the end of the struct at the address.
  struct pair u = {{0, 0}, 0};
  ((struct flat *) &u.first)->z = 1;
  __goblint_check(u.first.x == 0);
  __goblint_check(u.z == 0); // UNKNOWN!
  struct flat w = {0, 0, 0};
  *(long long *) &w.x = -1;
  __goblint_check(w.y == 0); // UNKNOWN!
  __goblint_check(w.z == 0);

  // An index counts objects of the other struct type.
  struct a array[2] = {{1, 1}, {2, 2}};
  struct word *words = (struct word *) array;
  int second = words[1].w;
  __goblint_check(second == 2); // UNKNOWN!
  struct b *between = (struct b *) ((char *) array + sizeof(int));
  __goblint_check(between->x == 1); // UNKNOWN (the index counts bytes)
  __goblint_check(between->y == 1); // UNKNOWN!

  // The last field is an array of unknown length.
  struct flat s = {0, 0, 0};
  ((struct tail *) &s)->rest[1] = 1;
  __goblint_check(s.x == 0);
  __goblint_check(s.z == 0); // UNKNOWN!

  // allocated memory
  struct a *h = malloc(sizeof(struct a));
  if (h == NULL)
    return 0;
  h->x = 0;
  h->y = 0;
  ((struct b *) h)->x = 1;
  __goblint_check(h->x == 0); // UNKNOWN!
  __goblint_check(h->y == 0);
  void *v = malloc(sizeof(struct a));
  if (v == NULL)
    return 0;
  struct a *va = v;
  struct b *vb = v;
  va->x = 0;
  vb->x = 1;
  __goblint_check(va->x == 0); // UNKNOWN!
  return 0;
}
