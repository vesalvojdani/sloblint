// As 96-recursive-formal-rebind, after the program has become multithreaded.
// The depth-1 n is one weakly updated cell with the depth-0 n, and the value 5 of the depth-2 n must not replace it.
#include <pthread.h>
#include <goblint.h>

void *t(void *arg) { return NULL; }

void f(int d, int n, int *pn) {
  if (d == 0)
    f(1, 2, &n);
  else if (d == 1) {
    f(2, 5, 0);
    __goblint_check(n == 2); // UNKNOWN
    __goblint_check(n != 5); // UNKNOWN
  }
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  f(0, 3, NULL);
  return 0;
}
