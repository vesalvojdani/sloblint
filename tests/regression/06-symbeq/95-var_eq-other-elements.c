// PARAM: --set ana.activated[+] var_eq
// The index of a pointer counts objects of the pointer's target type, not elements of the array that it points into.
#include <goblint.h>

struct pair {
  int a, b;
};

struct one {
  int c;
};

int main() {
  int m[6] = {1, 2, 3, 4, 5, 6};
  int (*rows)[3] = (int (*)[3]) m;
  int x = m[4];
  rows[1][1] = 0; // m[4]
  __goblint_check(x == m[4]); // UNKNOWN!

  struct pair *pairs = (struct pair *) m;
  int y = m[3];
  pairs[1].b = 0; // m[3]
  __goblint_check(y == m[3]); // UNKNOWN!

  struct pair s[3] = {{1, 2}, {3, 4}, {5, 6}};
  struct one *ones = (struct one *) s;
  int z = s[1].b;
  ones[3].c = 0; // s[1].b
  __goblint_check(z == s[1].b); // UNKNOWN!

  int u = s[1].b;
  s[2].a = 0;
  pairs[0].a = 0;
  __goblint_check(u == s[1].b);
  return 0;
}
