// PARAM: --set ana.activated[+] region
// pthread_setspecific keeps its value argument: a fresh block read back with pthread_getspecific and published is not fresh.
#include <pthread.h>
#include <stdlib.h>
struct pl { int v; };
pthread_key_t key;
struct pl *g;
pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
void *t(void *a) {
  struct pl *p = malloc(sizeof *p);
  pthread_setspecific(key, p);
  struct pl *q = pthread_getspecific(key);
  pthread_mutex_lock(&m);
  g = q;
  pthread_mutex_unlock(&m);
  p->v = 1; // RACE!
  return 0;
}
int main() {
  pthread_key_create(&key, 0);
  pthread_t th;
  pthread_create(&th, 0, t, 0);
  struct pl *r;
  pthread_mutex_lock(&m);
  r = g;
  pthread_mutex_unlock(&m);
  if (r)
    r->v = 2; // RACE!
  pthread_join(th, 0);
  return 0;
}
