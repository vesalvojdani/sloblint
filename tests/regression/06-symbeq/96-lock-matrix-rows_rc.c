// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks
// A pointer to the first element of a row may run over all rows, so the index of the row does not determine the mutex.
#include <pthread.h>

int matrix[2][2];
pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

struct table {
  pthread_mutex_t m;
  int cells[2][2];
} table = {.m = PTHREAD_MUTEX_INITIALIZER};

void clear(struct table *t) {
  int i = 0;
  int *p = matrix[i], *q = t->cells[i];
  pthread_mutex_lock(&m[i]);
  for (int k = 0; k < 4; k++)
    p[k] = 0; // RACE!
  pthread_mutex_unlock(&m[i]);

  pthread_mutex_lock(&t->m);
  for (int k = 0; k < 4; k++)
    q[k] = 0; // NORACE
  pthread_mutex_unlock(&t->m);
}

void count(struct table *t, int i) {
  pthread_mutex_lock(&m[i]);
  matrix[i][1]++; // RACE!
  pthread_mutex_unlock(&m[i]);

  pthread_mutex_lock(&t->m);
  t->cells[i][1]++; // NORACE
  pthread_mutex_unlock(&t->m);
}

void *t_fun(void *arg) {
  count(arg, 1);
  return NULL;
}

int main(void) {
  struct table *t = &table;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, t);
  clear(t);
  pthread_join(id, NULL);
  return 0;
}
