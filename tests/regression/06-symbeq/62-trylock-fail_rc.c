// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The thread cannot take the lock and accesses p->d without it.
#include <pthread.h>
#include <stdlib.h>

struct s {
  pthread_mutex_t m;
  int d;
};

void *t_fun(void *arg) {
  struct s *p = arg;
  int r = pthread_mutex_trylock(&p->m); // fails, because main holds the lock
  p->d++; // RACE!
  if (r == 0)
    pthread_mutex_unlock(&p->m);
  return NULL;
}

int main() {
  struct s *p = malloc(sizeof(struct s));
  pthread_mutex_init(&p->m, NULL);
  p->d = 0;
  pthread_t id;
  pthread_mutex_lock(&p->m);
  pthread_create(&id, NULL, t_fun, p);
  p->d++; // RACE!
  pthread_join(id, NULL);
  pthread_mutex_unlock(&p->m);
  return 0;
}
