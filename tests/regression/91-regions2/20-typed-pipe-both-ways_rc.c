// PARAM: --set ana.activated[+] region
// A pointer to a fresh block passes through a pipe in typed buffers: write(&p) sends it, read(&q)
// receives it; the thread links a node of its own into the block and main reaches the node.
// p->next stays unset until the thread stores it: base, which ignores the store through q, would read null.
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>
#include <unistd.h>
struct pl { int v; struct pl *next; };
int fds[2];
sem_t s;
void *t(void *a) {
  struct pl *q;
  if (read(fds[0], &q, sizeof q) == sizeof q) {
    struct pl *n = malloc(sizeof *n);
    n->next = 0;
    q->next = n;
    sem_post(&s);
    n->v = 1; // RACE!
  }
  return 0;
}
int main() {
  pipe(fds);
  sem_init(&s, 0, 0);
  struct pl *p = malloc(sizeof *p);
  p->v = 0;
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  write(fds[1], &p, sizeof p);
  sem_wait(&s);
  struct pl *r = p->next;
  if (r)
    r->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
