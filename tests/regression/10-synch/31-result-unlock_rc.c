#include <pthread.h>

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
int data;
int i;
int a[2];

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  data = 1; // RACE!
  i = 1; // RACE!
  a[0] = 1; // RACE!
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&m);
  data = pthread_mutex_unlock(&m); // RACE! (written after the unlock)

  pthread_mutex_lock(&m);
  a[i] = pthread_mutex_unlock(&m); // RACE! (i may also be read after the unlock)

  pthread_join(id, NULL);
  return 0;
}
