// PARAM: --set ana.activated[+] region --enable exp.region-offsets
// The pattern of wait queues in kernels: a waiter on the stack of the sleeping thread, linked into a global
// list by one of its members.  The other thread gets back from the member to the waiter and uses another member.
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
struct list_head { struct list_head *next, *prev; };
struct request { int state; };
struct waiter { struct request *req; struct list_head entry; };
struct list_head queue = { &queue, &queue };
pthread_mutex_t queue_lock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t state_lock = PTHREAD_MUTEX_INITIALIZER;

static void list_add_tail(struct list_head *n, struct list_head *h) {
  n->prev = h->prev;
  n->next = h;
  h->prev->next = n;
  h->prev = n;
}

void *waker(void *arg) {
  pthread_mutex_lock(&queue_lock);
  if (queue.next != &queue) {
    struct waiter *w = (struct waiter *)((char *)queue.next - offsetof(struct waiter, entry));
    w->req->state = 1; // RACE!
  }
  pthread_mutex_unlock(&queue_lock);
  return NULL;
}

int main(void) {
  pthread_t id;
  struct waiter w;
  w.req = malloc(sizeof(struct request));
  w.req->state = 0;
  pthread_create(&id, NULL, waker, NULL);
  pthread_mutex_lock(&queue_lock);
  list_add_tail(&w.entry, &queue);
  pthread_mutex_unlock(&queue_lock);
  pthread_mutex_lock(&state_lock);
  w.req->state = 2; // RACE!
  pthread_mutex_unlock(&state_lock);
  pthread_join(id, NULL);
  return 0;
}
