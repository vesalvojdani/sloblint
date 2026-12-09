// PARAM: --set ana.activated[+] region
// The address of a local variable is passed to a thread, and the parent writes the variable directly
// under a different mutex: the writes race.
#include <pthread.h>

pthread_mutex_t mutex1 = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex2 = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  int *p = arg;
  pthread_mutex_lock(&mutex1);
  (*p)++; // RACE!
  pthread_mutex_unlock(&mutex1);
  return NULL;
}

int main(void) {
  pthread_t id;
  int local = 0;
  int *escaped_member = &local;

  pthread_create(&id, NULL, t_fun, escaped_member);
  pthread_mutex_lock(&mutex2);
  local++; // RACE!
  pthread_mutex_unlock(&mutex2);
  pthread_join(id, NULL);
  return 0;
}
