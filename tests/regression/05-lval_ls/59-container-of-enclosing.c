// container_of with a member that is nested in the container, so that the subtracted offset leaves the innermost struct or array.
// The pattern is that of a Linux driver whose work handler or timer callback gets a pointer to a member of its private data.
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>

#define container_of(ptr, type, member) ({ void *__mptr = (void *)(ptr); (type *)(__mptr - offsetof(type, member)); })

struct work { void (*func)(struct work *); long data; };
struct dev { int num; struct work w; };
struct priv { int id; struct dev d; int count; int other; };
struct hcd { int state; unsigned long hcd_priv[]; };
struct port { struct work w; int status; };
struct vhci { int id; int resuming; struct port ports[2]; };

// a global object
struct priv p;

void handler(struct work *w) {
  struct priv *q = container_of(w, struct priv, d.w);
  q->count = 1; // RACE!
  q->id = 1; // NORACE
}

// a heap object reached through a stored pointer
struct work *pending;

void heap_handler(struct work *w) {
  struct priv *q = container_of(w, struct priv, d.w);
  q->count = 1; // RACE!
  q->id = 1; // NORACE
}

// private data in a flexible array member, and back to the object that contains it
struct hcd *the_hcd;

struct vhci *hcd_to_vhci(struct hcd *hcd) { return (struct vhci *)hcd->hcd_priv; }
struct hcd *vhci_to_hcd(struct vhci *v) { return container_of(v, struct hcd, hcd_priv); }

// from the first member of an element of an array in the private data to the element
void port_handler(struct work *w) {
  container_of(w, struct port, w)->status = 1; // RACE!
}

void *worker(void *arg) {
  struct work *w = &p.d.w;
  w->func(w);
  w = pending;
  w->func(w);
  vhci_to_hcd(hcd_to_vhci(the_hcd))->state = 1; // RACE!
  port_handler(&hcd_to_vhci(the_hcd)->ports[1].w);
  return NULL;
}

int main(void) {
  pthread_t id;
  struct priv *q = malloc(sizeof(struct priv));
  p.d.w.func = handler;
  q->d.w.func = heap_handler;
  pending = &q->d.w;
  the_hcd = malloc(sizeof(struct hcd) + sizeof(struct vhci));

  pthread_create(&id, NULL, worker, NULL);
  p.count = 2; // RACE!
  p.other = 2; // NORACE
  q->count = 2; // RACE!
  q->other = 2; // NORACE
  the_hcd->state = 2; // RACE!
  hcd_to_vhci(the_hcd)->ports[1].status = 2; // RACE!
  pthread_join(id, NULL);
  return 0;
}
