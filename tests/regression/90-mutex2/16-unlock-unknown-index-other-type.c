// An array of mutexes is also used as an array of rows of two mutexes. The index of the row does not count mutexes: row 1 starts at mutexes[2].
#include <pthread.h>
#include <unistd.h>

struct row { pthread_mutex_t in_row[2]; };
pthread_mutex_t mutexes[4] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
long global;

void *t_fun(void *arg) {
  sleep(1);
  pthread_mutex_lock(&mutexes[2]);
  global = 1; // RACE!
  pthread_mutex_unlock(&mutexes[2]);
  return NULL;
}

int main(int argc, char **argv) {
  pthread_t id;
  int i = argc > 1000; // 0
  struct row *rows = (struct row *) mutexes;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&mutexes[2]);
  pthread_mutex_unlock(&rows[1].in_row[i]);
  global = 2; // RACE!
  pthread_join(id, NULL);
  return 0;
}
