// PARAM: --enable ana.int.interval
// Refinement by a comparison of pointers into the same array with different indices.
#include <goblint.h>

struct s {
  int first;
  int arr[3];
} s1, s2;

int arr[10];
int matrix[2][4];

int main(void) {
  int r1, r2, r3; // rand
  struct s *p = r1 ? &s1 : &s2;

  int *a = &p->arr[2];
  int *b = r2 ? &p->arr[1] : &p->first;
  if (a == b) { // NOCRASH
    __goblint_check(0); // TODO NOWARN (unreachable)
  }
  if (b == a) { // NOCRASH
    __goblint_check(0); // TODO NOWARN (unreachable)
  }

  // The addresses are the same, but the index of the second one is 4 for Goblint.
  int *next = arr + 1;
  char *next_bytes = (char *)arr + sizeof(int);
  if ((char *)next == next_bytes) {
    __goblint_check(1); // reachable
  }

  // The end of the first row is the start of the second row.
  int *end = r3 ? matrix[0] + 4 : matrix[0] + 1;
  int *start = matrix[1];
  if (end == start) {
    __goblint_check(1); // reachable
  }
  return 0;
}
