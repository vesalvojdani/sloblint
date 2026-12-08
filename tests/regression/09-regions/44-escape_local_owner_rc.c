// PARAM: --set ana.activated[+] region
// The thread argument is a pointer variable whose region owner is a local
// stack object. Escaping the member must publish that existing owner instead
// of replacing the component with an unrelated synthetic owner.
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
