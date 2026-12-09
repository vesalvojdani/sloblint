// PARAM: --set ana.activated[+] region
// main writes the bytes of a pointer to a fresh block into a pipe; the thread reads them
// back into a pointer and writes to the block.
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
struct pl { int v; };
int fds[2];
void *t(void *a) {
  struct pl *q;
  if (read(fds[0], &q, sizeof q) == sizeof q)
    q->v = 1; // RACE!
  return 0;
}
int main() {
  pipe(fds);
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *p = malloc(sizeof(struct pl));
  write(fds[1], &p, sizeof p);
  p->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
