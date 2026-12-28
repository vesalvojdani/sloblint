// A signal handler may change a volatile object between two reads in one expression.
#include <signal.h>
#include <goblint.h>

volatile sig_atomic_t v;
int a[2];

void handler(int sig) {
  v = 1;
}

int main(void) {
  a[1] = 1;
  signal(SIGALRM, handler);

  __goblint_check(v == v); // UNKNOWN!
  __goblint_check(v - v == 0); // UNKNOWN!
  __goblint_check(a[v] == a[v]); // UNKNOWN!
  if (v != v)
    __goblint_check(1); // reachable
  return 0;
}
