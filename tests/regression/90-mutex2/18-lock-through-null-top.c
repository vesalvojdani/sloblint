// PARAM: --set sem.null-pointer.dereference assume_top
// Like 17, but it is not assumed that nothing is accessed at null, so locking there may succeed.
#include <pthread.h>

struct device {
  int id;
  pthread_mutex_t mutex;
  int counter;
} object = {.mutex = PTHREAD_MUTEX_INITIALIZER};

struct device *published; // NULL or &object
pthread_mutex_t published_mutex = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  struct device *d;
  pthread_mutex_lock(&published_mutex);
  d = published;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(&d->mutex);
  object.counter++; // RACE
  pthread_mutex_unlock(&d->mutex);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&published_mutex);
  published = &object;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(&object.mutex);
  object.counter++; // RACE
  pthread_mutex_unlock(&object.mutex);
  return 0;
}
