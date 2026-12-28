// The address of x is stored in g. Only with sequential consistency or a common mutex does a thread that reads it also see x == 1.
#include <pthread.h>
#include <goblint.h>

int *g; // read without synchronization
int *h; // protected by m
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;

void *reader(void *arg) {
  int *p = g;
  if (p) {
    int r = *p;
    __goblint_check(r == 1); // relies on the assumption
  }
  pthread_mutex_lock(&m);
  if (h)
    __goblint_check(*h == 1);
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  int x = 0, y = 0, z = 1;
  g = &z; // before the thread is created
  pthread_create(&id, NULL, reader, NULL);
  x = 1;
  y = 1;
  g = &x;
  pthread_mutex_lock(&m);
  h = &y;
  pthread_mutex_unlock(&m);
  pthread_join(id, NULL);
  return 0;
}
