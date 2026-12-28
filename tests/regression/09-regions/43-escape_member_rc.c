// PARAM: --set ana.activated[+] region
// A pointer to a fresh block is passed to a thread; the parent writes to the block through another pointer
// to it, and the two threads hold different mutexes: the writes race.
#include <pthread.h>
#include <stdlib.h>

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
  int *owner = malloc(sizeof(int));
  int *escaped_alias = owner;

  pthread_create(&id, NULL, t_fun, escaped_alias);
  pthread_mutex_lock(&mutex2);
  (*owner)++; // RACE!
  pthread_mutex_unlock(&mutex2);
  pthread_join(id, NULL);
  return 0;
}
