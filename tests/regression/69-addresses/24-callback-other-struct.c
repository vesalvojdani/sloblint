// Two kinds of allocated blocks hold an event with a callback, as in the event loop of memcached.
// Goblint does not know which kind the argument of handler is. The write to c->left must not make the callbacks in the other kind unknown.
#include <goblint.h>
#include <pthread.h>
#include <stdlib.h>

struct event { struct base *base; void (*cb)(void *); void *arg; };
struct base { struct event *added; };
struct worker { struct base *base; struct event notify; };
struct conn { struct event event; int left; };

void event_add(struct event *ev) { ev->base->added = ev; }

void handler(void *arg) {
  struct conn *c = arg;
  __goblint_check(1); // reachable
  while (c->left > 0) c->left--;
}

void notify(void *arg) {
  struct worker *me = arg;
  struct conn *c = calloc(1, sizeof(struct conn));
  __goblint_check(1); // reachable
  c->left = 3; c->event.cb = handler; c->event.arg = c; c->event.base = me->base;
  event_add(&c->event);
}

void *worker(void *arg) {
  struct worker *me = arg;
  for (int i = 0; i < 2; i++) { struct event *ev = me->base->added; ev->cb(ev->arg); }
  return NULL;
}

int main(void) {
  struct worker *threads = calloc(4, sizeof(struct worker));
  pthread_t id[4];
  for (int i = 0; i < 4; i++) {
    struct worker *me = &threads[i];
    me->base = calloc(1, sizeof(struct base));
    me->notify.cb = notify; me->notify.arg = me; me->notify.base = me->base;
    event_add(&me->notify);
    pthread_create(&id[i], NULL, worker, me);
  }
  for (int i = 0; i < 4; i++) pthread_join(id[i], NULL);
  return 0;
}
