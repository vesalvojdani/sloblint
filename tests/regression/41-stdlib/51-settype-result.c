#include <pthread.h>
#include <goblint.h>

int main(void) {
  pthread_mutexattr_t attr;
  int r = 7;
  r = pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
  __goblint_check(r == 7); // UNKNOWN!
  return 0;
}
