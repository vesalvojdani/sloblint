// NOMAC PARAM: --set ana.activated[+] 'pthreadBarriers'
#include <pthread.h>

pthread_barrier_t barrier;
int who;

void *t_fun(void *arg) {
  pthread_barrier_wait(&barrier);
  who = 5; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_barrier_init(&barrier, NULL, 2);
  pthread_create(&id, NULL, t_fun, NULL);

  who = pthread_barrier_wait(&barrier); // RACE! (written after the barrier)

  pthread_join(id, NULL);
  return 0;
}
