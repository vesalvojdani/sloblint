// PARAM: --set ana.activated[+] memOutOfBounds --enable ana.int.interval --enable ana.arrayoob --set ana.base.arrays.domain partitioned
// Neither the lock of an array element at an unknown index nor offsetof reads a pointer.
#include <pthread.h>
#include <stdlib.h>

struct s {
  int datum;
  pthread_mutex_t mutex;
} a[10];

struct list {
  struct list *next;
};

struct item {
  int datum;
  struct list list;
};

int main(void) {
  int i = rand();
  if (i < 0 || i >= 10)
    return 0;
  pthread_mutex_lock(&a[i].mutex); // NOWARN
  a[i].datum = 1; // NOWARN
  pthread_mutex_unlock(&a[i].mutex);

  struct item x;
  struct list *p = &x.list;
  struct item *q = (struct item *)((char *)p - (size_t)&((struct item *)0)->list); // NOWARN
  return 0;
}
