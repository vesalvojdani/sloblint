// A char pointer to a struct can access all of its bytes (C11 6.3.2.3p7), also if the struct starts with a char array.
#include <goblint.h>
#include <stddef.h>
#include <string.h>

struct slot {
  char name[8];
  int *n;
  int k;
};

struct nested {
  struct { unsigned char c[4]; int len; } h;
  int k;
};

struct obj {
  int id;
  struct { char kind; int len; } h;
  int count;
};

struct other {
  int x;
  int y;
};

struct bits {
  unsigned char low : 4;
  unsigned char high : 4;
};

int g;

void copy(char *d, const char *s, size_t n) {
  while (n--)
    *d++ = *s++;
}

void copy_lib(char *d, const char *s, size_t n) {
  memcpy(d, s, n);
}

void fill(void *p, int c, size_t n) {
  unsigned char *d = p;
  for (size_t i = 0; i < n; i++)
    d[i] = c;
}

int main() {
  struct slot a = {"a", &g, 1}, b = {"b", 0, 2};
  copy((char *) &b, (char *) &a, sizeof(a));
  __goblint_check(b.n == 0); // UNKNOWN! (it is &g)
  __goblint_check(b.k == 2); // UNKNOWN! (it is 1)

  struct slot c = {"c", 0, 3};
  copy_lib((char *) &c, (char *) &a, sizeof(a));
  __goblint_check(c.n == 0); // UNKNOWN! (it is &g)
  __goblint_check(c.k == 3); // UNKNOWN! (it is 1)

  struct nested x = {{"x", 1}, 2};
  fill(&x, 0, sizeof(x));
  __goblint_check(x.h.len == 1); // UNKNOWN! (it is 0)
  __goblint_check(x.k == 2); // UNKNOWN! (it is 0)

  // read after the first member
  char *p = (char *) &a;
  int sum = 0;
  for (size_t i = offsetof(struct slot, k); i < sizeof(a); i++)
    sum += p[i];
  __goblint_check(sum == 0); // UNKNOWN! (it is 1)

  // backwards
  struct slot e = {"e", 0, 5};
  char *q = (char *) &e + sizeof(e);
  for (size_t i = 0; i < sizeof(e); i++)
    *--q = 1;
  __goblint_check(e.k == 5); // UNKNOWN! (it is 0x01010101)

  // a member at its offset
  struct slot f = {"f", 0, 6};
  *(int *) ((char *) &f + offsetof(struct slot, k)) = 7;
  __goblint_check(f.k == 6); // UNKNOWN! (it is 7)

  // container_of for a member that starts with a char
  struct obj o = {1, {2, 3}, 4};
  struct obj *r = (struct obj *) ((char *) &o.h - offsetof(struct obj, h));
  r->count = 5;
  __goblint_check(o.count == 4); // UNKNOWN! (it is 5)

  // a cast to another struct type
  struct slot h = {"h", 0, 8};
  ((struct other *) (char *) &h)->x = 9;
  __goblint_check(h.name[0] == 'h'); // UNKNOWN! (it is 9)

  // a bit-field as first member
  struct bits t = {1, 2};
  __goblint_check(*(unsigned char *) &t == 1); // UNKNOWN! (it is 0x21)

  // a pointer to the first member stays in it
  char *s = a.name;
  for (int i = 0; i < 8; i++)
    s[i] = 'z';
  s = (char *) &a.name;
  for (int i = 0; i < 8; i++)
    s[i] = 'z';
  __goblint_check(a.n == &g);
  __goblint_check(a.k == 1);
  return 0;
}
