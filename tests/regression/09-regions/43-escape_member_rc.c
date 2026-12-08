// PARAM: --set ana.activated[+] region
// An escaped alias must promote the entire bullet component. In particular,
// the parent may keep accessing the allocation through a different alias than
// the one passed to the child.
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
