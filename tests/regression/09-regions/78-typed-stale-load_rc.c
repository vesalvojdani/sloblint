// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// q = p->peer is loaded through p = &tp->port and points to P2, a different struct port; the
// write through q races with the other thread's write through direct.
#include <pthread.h>
struct port { struct port *peer; int v; };
struct tty { int stopped; struct port port; };

struct port P2;
struct tty T = { .port = { .peer = &P2 } };
struct tty *tp = &T;
struct port *direct = &P2;

void *t1(void *a) {
  struct port *p = &tp->port;
  struct port *q = p->peer;
  q->v = 1;                          // RACE!
  return 0;
}
void *t2(void *a) {
  struct port *r = direct;
  r->v = 2;                          // RACE!
  return 0;
}
int main(void) {
  pthread_t a, b;
  pthread_create(&a, 0, t1, 0);
  pthread_create(&b, 0, t2, 0);
  pthread_join(a, 0); pthread_join(b, 0);
  return 0;
}
