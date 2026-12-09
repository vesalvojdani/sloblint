// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// back = port->owner is loaded through port = &t->port and points to the whole struct T;
// the unlocked read of back->stopped races with the locked write of T.stopped.
#include <pthread.h>
struct tty;
struct port { struct tty *owner; };
struct tty { int stopped; struct port port; };

struct tty T = { .port = { .owner = &T } };
struct tty *tp = &T;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

int tx_stopped(struct port *port) {
  struct tty *back = port->owner;
  return back->stopped;             // RACE! (unlocked read)
}
int tx(struct tty *t) {
  struct port *port = &t->port;
  return tx_stopped(port);
}
void stop_tty(struct tty *t) {
  pthread_mutex_lock(&m);
  t->stopped = 1;                   // RACE! (locked write)
  pthread_mutex_unlock(&m);
}
void *txt(void *a) { tx(tp); return 0; }
void *stopt(void *a) { stop_tty(&T); return 0; }
int main(void) {
  pthread_t t1, t2;
  pthread_create(&t1, 0, txt, 0);
  pthread_create(&t2, 0, stopt, 0);
  pthread_join(t1, 0); pthread_join(t2, 0);
  return 0;
}
