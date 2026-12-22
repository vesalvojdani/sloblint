// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// Twin of 65 and 66: the results are assigned to variables on which no held lock depends.
#include <pthread.h>
#include <stdlib.h>

struct s {
  pthread_mutex_t m, m2;
  int d;
};

int get_value(void) {
  return 5;
}

void *t_fun(void *arg) {
  struct s *p = arg;
  int r = pthread_mutex_lock(&p->m);
  int v = get_value();
  p->d = v; // NORACE
  r = pthread_mutex_lock(&p->m2);
  p->d++; // NORACE
  r = pthread_mutex_unlock(&p->m2);
  p->d++; // NORACE
  r = pthread_mutex_unlock(&p->m);
  return NULL;
}

int main() {
  struct s *p = malloc(sizeof(struct s));
  pthread_mutex_init(&p->m, NULL);
  pthread_mutex_init(&p->m2, NULL);
  p->d = 0;
  pthread_t id1, id2;
  pthread_create(&id1, NULL, t_fun, p);
  pthread_create(&id2, NULL, t_fun, p);
  return 0;
}
