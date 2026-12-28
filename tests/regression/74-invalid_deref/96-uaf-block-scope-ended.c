//PARAM: --set ana.activated[+] useAfterFree
// CIL lifts block-scoped locals to function scope, so the end of their lifetime at the
// end of their block is not tracked; an access through a pointer to one declares that.
#include <stdio.h>

int main(void) {
  int *p;
  int y = 2;
  int *q = &y;
  {
    int x = 1;
    p = &x;
    x = 3; // NOWARN (names x within its block)
    int a[2] = {1, 2};
    *(a + 1) = 5; // NOWARN (names a within its block)
    static int s = 4;
    int *r = &s;
    printf("%d\n", *r); // NOWARN (static storage)
  }
  printf("%d\n", *p); // WARN (assumption: x's block has not ended, but it has)
  printf("%d\n", *q); // NOWARN (y is not block-scoped)
  int *u;
  for (int i = 0; i < 2; i++)
    u = &i;
  printf("%d\n", *u); // WARN (the target may also be unknown, because the loop may not be entered)
  return 0;
}
