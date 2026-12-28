// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// Both threads may hold the lock for reading at the same time.
#include <pthread.h>
#include <stdlib.h>

struct s {
  pthread_rwlock_t l;
  int d;
};

void *t_fun(void *arg) {
  struct s *p = arg;
  pthread_rwlock_rdlock(&p->l);
  p->d++; // RACE!
  pthread_rwlock_unlock(&p->l);
  return NULL;
}

int main() {
  struct s *p = malloc(sizeof(struct s));
  pthread_rwlock_init(&p->l, NULL);
  p->d = 0;
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t_fun, p);
  pthread_create(&id2, NULL, t_fun, p);
  return 0;
}
