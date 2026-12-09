// PARAM: --set ana.activated[+] region --set exp.region-offsets true
// gw points to a member of d; the thread loads gw from memory, recovers d with container_of
// and writes through d.buf, which main also writes.
#include <pthread.h>
#include <stdlib.h>
#include <stddef.h>
struct work { int pending; };
struct dev { int *buf; struct work w; } d;
struct work *gw = &d.w;
void *t(void *a) {
  struct dev *dd = (struct dev *)((char *)gw - offsetof(struct dev, w));
  *dd->buf = 1; // RACE!
  return 0;
}
int main() {
  d.buf = malloc(sizeof(int));
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  *d.buf = 2; // RACE!
  return 0;
}
