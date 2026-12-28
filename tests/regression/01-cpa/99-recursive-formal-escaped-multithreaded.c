// The cell of the formal n stands for the depth-0 and the depth-1 copy, and n has escaped in a multithreaded program.
// The write through pn under the lock only changes the depth-0 copy, so it must not replace the value of the cell.
#include <pthread.h>
#include <goblint.h>

int *g;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void *t(void *arg) { return NULL; }

void f(int d, int n, int *pn) {
  if (d == 0)
    f(1, 2, &n);
  else {
    pthread_mutex_lock(&m);
    g = &n;
    *pn = 7;
    __goblint_check(n == 2); // UNKNOWN
    __goblint_check(n != 7); // UNKNOWN
    pthread_mutex_unlock(&m);
  }
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t, NULL);
  f(0, 3, NULL);
  return 0;
}
