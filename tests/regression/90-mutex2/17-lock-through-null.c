// The pointers may be null. Locking and unlocking crash there, also at a member of an object at null.
// So a thread that goes on has locked the mutex of the object, and has not unlocked any other mutex.
#include <pthread.h>

struct device {
  int id;
  pthread_mutex_t mutex;
  int counter;
  int other;
} object = {.mutex = PTHREAD_MUTEX_INITIALIZER};

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond = PTHREAD_COND_INITIALIZER;
int by_pointer, by_trylock, by_wait, kept, released;

struct device *published; // NULL or &object
pthread_mutex_t *pointer; // NULL or &mutex
pthread_mutex_t published_mutex = PTHREAD_MUTEX_INITIALIZER;

void *member_fun(void *arg) {
  struct device *d;
  pthread_mutex_lock(&published_mutex);
  d = published;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(&d->mutex);
  object.counter++; // NORACE
  pthread_mutex_unlock(&d->mutex);
  object.other++; // RACE!
  return NULL;
}

void *pointer_fun(void *arg) {
  pthread_mutex_t *m;
  pthread_mutex_lock(&published_mutex);
  m = pointer;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(m);
  by_pointer++; // NORACE
  pthread_cond_wait(&cond, m);
  by_wait++; // NORACE
  pthread_mutex_unlock(m);

  if (pthread_mutex_trylock(m) == 0) {
    by_trylock++; // NORACE
    pthread_mutex_unlock(m);
  }
  return NULL;
}

void *unlock_fun(void *arg) {
  struct device *d;
  pthread_mutex_lock(&published_mutex);
  d = published;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(&mutex);
  pthread_mutex_lock(&object.mutex);
  pthread_mutex_unlock(&d->mutex);
  kept++; // NORACE
  released++; // RACE!
  pthread_mutex_unlock(&mutex);
  return NULL;
}

int main(void) {
  pthread_t id1, id2, id3;
  pthread_create(&id1, NULL, member_fun, NULL);
  pthread_create(&id2, NULL, pointer_fun, NULL);
  pthread_create(&id3, NULL, unlock_fun, NULL);

  pthread_mutex_lock(&published_mutex);
  published = &object;
  pointer = &mutex;
  pthread_mutex_unlock(&published_mutex);

  pthread_mutex_lock(&object.mutex);
  object.counter++; // NORACE
  object.other++; // RACE!
  released++; // RACE!
  pthread_mutex_unlock(&object.mutex);

  pthread_mutex_lock(&mutex);
  by_pointer++; // NORACE
  by_trylock++; // NORACE
  by_wait++; // NORACE
  kept++; // NORACE
  pthread_mutex_unlock(&mutex);
  return 0;
}
