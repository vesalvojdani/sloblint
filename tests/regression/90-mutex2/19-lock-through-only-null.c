// The pointer to the mutex is assigned through the type of a common header. Goblint misses this and takes it for null.
// So the code after a lock at a pointer that is definitely null for Goblint is not dead.
#include <pthread.h>

struct header {
  int kind;
  pthread_mutex_t *lock;
};

struct object {
  int kind;
  pthread_mutex_t *lock;
  int other;
} object;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int global;

void set_lock(struct header *h) {
  h->lock = &mutex;
}

void *t_fun(void *arg) {
  pthread_mutex_lock(object.lock);
  global++; // RACE!
  pthread_mutex_unlock(object.lock);
  return NULL;
}

int main(void) {
  pthread_t id;
  set_lock((struct header *)&object);
  pthread_create(&id, NULL, t_fun, NULL);
  global++; // RACE!
  pthread_join(id, NULL);
  return 0;
}
