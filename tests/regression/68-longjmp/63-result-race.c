#include <pthread.h>
#include <setjmp.h>

pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
jmp_buf env;
int g;
volatile int jumped;

void *t_fun(void *arg) {
  pthread_mutex_lock(&m);
  g = 1; // RACE!
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&m);
  g = setjmp(env); // RACE! (written without the mutex when it returns the second time)
  if (!jumped) {
    jumped = 1;
    pthread_mutex_unlock(&m);
    longjmp(env, 1);
  }

  pthread_join(id, NULL);
  return 0;
}
