// Pointers that are moved over the bytes of a struct from a member in its middle reach the members around it.
#include <goblint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

int g;

struct slot { int k; int *n; int *m; };
struct ints { int k; int a; int b; int c; };
struct array { int k; int a[2]; int c; };
struct in { int a; int b; };
struct nested { int k; struct in i; int l; };
struct mixed { int k; char t; short u; long v; };
struct with_union { int k; union { char c[8]; int i[2]; } u; int m; };
struct inner_array { int k; struct in i[2]; int l; };

void fill(void *v, int n) {
  unsigned char *p = v;
  while (n > 0)
    p[--n] = 1;
}

void set(int *p, int n) {
  for (int i = 0; i < n; i++)
    p[i] = 1;
}

int main() {
  // copying the second half of a struct
  struct slot a = {1, 0, &g}, b = {0, 0, 0};
  char *d = (char *)&b + offsetof(struct slot, n), *s = (char *)&a + offsetof(struct slot, n);
  for (size_t i = 0; i < sizeof(b) - offsetof(struct slot, n); i++)
    d[i] = s[i];
  __goblint_check(b.m == 0); // UNKNOWN! (it is &g)

  // through an int pointer, also past the end of an array
  struct ints x = {0, 0, 0, 0};
  int *p = (int *)((char *)&x + offsetof(struct ints, a));
  for (int i = 0; i < 3; i++)
    p[i] = 7;
  __goblint_check(x.c == 0); // UNKNOWN! (it is 7)
  struct array y = {0, {0, 0}, 0};
  p = (int *)((char *)&y + offsetof(struct array, a));
  for (int i = 0; i < 3; i++)
    p[i] = 7;
  __goblint_check(y.c == 0); // UNKNOWN! (it is 7)

  // step by step, and backwards
  struct mixed z = {0, 0, 0, 0};
  char *c = (char *)&z + offsetof(struct mixed, t);
  while (c != (char *)(&z + 1))
    *c++ = 1;
  __goblint_check(z.v == 0); // UNKNOWN! (it is 0x0101010101010101)
  struct mixed w = {0, 0, 0, 0};
  c = (char *)&w + offsetof(struct mixed, v);
  for (int i = 1; i <= 8; i++)
    c[-i] = 1;
  __goblint_check(w.k == 0); // UNKNOWN! (it is 0x01010101)

  // out of a nested struct, a member, and an array element
  struct nested o = {0, {0, 0}, 0};
  c = (char *)&o.i;
  for (int i = 0; i < 12; i++)
    c[i] = 1;
  __goblint_check(o.l == 0); // UNKNOWN! (it is 0x01010101)
  struct ints q = {0, 0, 0, 0};
  set(&q.a, 2);
  __goblint_check(q.b == 0); // UNKNOWN! (it is 1)
  struct inner_array r = {0, {{0, 0}, {0, 0}}, 0};
  struct inner_array *pr = (struct inner_array *)((char *)&r.i[1].b - offsetof(struct inner_array, i[1].b));
  pr->l = 4;
  __goblint_check(pr == &r);
  __goblint_check(r.l == 4);

  // in a function that gets a void pointer, on the heap, and over a union
  struct ints t = {0, 0, 0, 0};
  fill((char *)&t + 4, 8);
  __goblint_check(t.b == 0); // UNKNOWN! (it is 0x01010101)
  struct ints *h = malloc(sizeof(struct ints));
  if (h == NULL)
    return 0;
  h->b = 0;
  c = (char *)h + offsetof(struct ints, a);
  for (int i = 0; i < 8; i++)
    c[i] = 1;
  __goblint_check(h->b == 0); // UNKNOWN! (it is 0x01010101)
  struct with_union u = {0, {{0}}, 0};
  c = (char *)&u + offsetof(struct with_union, u);
  for (int i = 0; i < 12; i++)
    c[i] = 1;
  __goblint_check(u.m == 0); // UNKNOWN! (it is 0x01010101)

  // memcpy, and a write to two members at once, which leaves the others
  struct ints e = {0, 0, 0, 0}, f = {0, 0, 3, 4};
  memcpy((char *)&e + 4, (char *)&f + 4, 12);
  __goblint_check(e.b == 0); // UNKNOWN! (it is 3)
  struct ints l = {1, 2, 3, 4};
  *(long *)((char *)&l + 8) = -1;
  __goblint_check(l.c == 4); // UNKNOWN! (it is -1)
  __goblint_check(l.k == 1);
  __goblint_check(l.a == 2);

  // a definite number of bytes or elements
  struct ints m = {1, 2, 3, 4};
  *(int *)((char *)&m.c - 2 * sizeof(int)) = 5;
  __goblint_check(m.a == 5);
  *(&m.c + (size_t)-1) = 6;
  __goblint_check(m.b == 6);
  __goblint_check(m.k == 1);
  return 0;
}
