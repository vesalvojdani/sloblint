// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// tty = port->state->tty is loaded through port = &up->port; the unlocked read of
// tty->stopped races with the locked write of T.stopped.
#include <pthread.h>
struct tty { int stopped; };
struct state { struct tty *tty; };
struct uport { int x_char; struct state *state; };
struct up8250 { int ier; struct uport port; };

struct tty T;
struct state S = { .tty = &T };
struct up8250 U = { .port = { .state = &S } };
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

int tx_stopped(struct uport *port) {
  struct tty *tty = port->state->tty;
  return tty->stopped;              // RACE!
}
int tx_chars(struct up8250 *up) {
  struct uport *port = &up->port;
  return tx_stopped(port);
}
void stop_tty(struct tty *tty) {
  pthread_mutex_lock(&m);
  tty->stopped = 1;                 // RACE!
  pthread_mutex_unlock(&m);
}
void *tx(void *a) { tx_chars(&U); return 0; }
void *stop(void *a) { stop_tty(&T); return 0; }
int main(void) {
  pthread_t t1, t2;
  pthread_create(&t1, 0, tx, 0);
  pthread_create(&t2, 0, stop, 0);
  pthread_join(t1, 0); pthread_join(t2, 0);
  return 0;
}
