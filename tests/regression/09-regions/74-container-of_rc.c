// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
/* Reduction of imx-bbm-key-injected: a work handler recovers its object with
 * container_of from a pointer to an embedded member, as
 * scmi_imx_bbm_pwrkey_check_for_events does; another thread reaches the same
 * object through a stored pointer, as scmi_imx_bbm_key_suspend does through
 * dev_get_drvdata. Both write keystate without a lock. */
#include <pthread.h>
#include <stddef.h>

#define container_of(ptr, type, member) \
  ((type *)((char *)(ptr) - offsetof(type, member)))

struct work_struct { void (*func)(struct work_struct *); };
struct delayed_work { struct work_struct work; int timer; };
struct device { void *driver_data; };
struct bbm { int keystate; struct delayed_work check_work; };

void check_for_events(struct work_struct *work);

struct bbm obj = { .check_work = { .work = { .func = check_for_events } } };
struct device dev;
struct delayed_work *pending;

void check_for_events(struct work_struct *work) {
  struct delayed_work *dw = container_of(work, struct delayed_work, work);
  struct bbm *b = container_of(dw, struct bbm, check_work);
  b->keystate = 1;                               // RACE!
}

void run_pending_work(void) {
  struct delayed_work *work = pending;
  if (!work) return;
  work->work.func(&work->work);                  /* like env-stubs.c:57 */
}

void *suspender(void *arg) {
  struct bbm *b = dev.driver_data;
  b->keystate = 0;                               // RACE!
  return NULL;
}

void *worker(void *arg) {
  pending = &obj.check_work;
  run_pending_work();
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
