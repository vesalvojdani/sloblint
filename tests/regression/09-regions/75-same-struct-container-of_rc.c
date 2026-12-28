// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// The handler recovers its object with container_of from a pointer to an embedded member of
// the same struct and writes keystate; another thread writes obj.keystate through a stored
// pointer. Both writes are unlocked.
#include <pthread.h>
#include <stddef.h>

#define container_of(ptr, type, member) \
  ((type *)((char *)(ptr) - offsetof(type, member)))

struct work_struct { void (*func)(struct work_struct *); };
struct bbm { int keystate; struct work_struct work; };
struct device { void *driver_data; };

void handler(struct work_struct *work);

struct bbm obj = { .work = { .func = handler } };
struct device dev;
struct bbm *pending;

void handler(struct work_struct *work) {
  struct bbm *b = container_of(work, struct bbm, work);
  b->keystate = 1;                               // RACE!
}

void run_pending(void) {
  struct bbm *b = pending;
  b->work.func(&b->work);
}

void *suspender(void *arg) {
  struct bbm *b = dev.driver_data;
  b->keystate = 0;                               // RACE!
  return NULL;
}

void *worker(void *arg) {
  pending = &obj;
  run_pending();
  return NULL;
}

int main(void) {
  pthread_t t0, t1;
  dev.driver_data = &obj;
  pthread_create(&t0, NULL, suspender, NULL);
  pthread_create(&t1, NULL, worker, NULL);
  pthread_join(t0, NULL);
  pthread_join(t1, NULL);
  return 0;
}
