// The address of a lock in private data, which is stored in an array of another type, does not follow the types.
#include <pthread.h>
#include <stdlib.h>

struct hcd { int state; unsigned long priv[]; };
struct dev { int id; pthread_mutex_t lock; int status; int speed; };

struct hcd *hcd;

void *worker(void *arg) {
  struct dev *d = (struct dev *)hcd->priv;
  pthread_mutex_t *lock = &d->lock;
  pthread_mutex_lock(lock);
  d->status = 1;
  pthread_mutex_unlock(lock);
  d->speed = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  hcd = malloc(sizeof(struct hcd) + sizeof(struct dev));
  struct dev *d = (struct dev *)hcd->priv;
  pthread_mutex_init(&d->lock, NULL);
  pthread_create(&id, NULL, worker, NULL);
  pthread_mutex_lock(&d->lock);
  d->status = 2;
  pthread_mutex_unlock(&d->lock);
  d->speed = 2; // RACE!
  pthread_join(id, NULL);
  return 0;
}
