// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"
// The result of a call is assigned to the variable of a held lock.
#include <pthread.h>
#include <stdlib.h>

struct s {
  pthread_mutex_t m;
  int d;
  struct s *next;
};

struct s *new(struct s *next) {
  struct s *p = malloc(sizeof(struct s));
  pthread_mutex_init(&p->m, NULL);
  p->d = 0;
  p->next = next;
  return p;
}

struct s *get_next(struct s *p) {
  return p->next;
}

void *t_fun(void *arg) {
  struct s *p = arg;
  pthread_mutex_lock(&p->m);
  p->d++; // RACE!
  pthread_mutex_unlock(&p->m);
  return NULL;
}

int main() {
  struct s *second = new(NULL);
  struct s *first = new(second);
  pthread_t id;
  pthread_create(&id, NULL, t_fun, second);

  struct s *p = first;
  pthread_mutex_lock(&p->m);
  p = get_next(p); // p = second, but first->m is held
  p->d++; // RACE!
  pthread_mutex_unlock(&first->m);
  return 0;
}
