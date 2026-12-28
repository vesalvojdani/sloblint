// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks --set ana.activated[+] region --enable exp.region-offsets --enable ana.sv-comp.functions
// The threads hold the mutexes of two different elements when they access the same memory.
#include <pthread.h>
#include <stdlib.h>

struct data { int d; };
struct elem { pthread_mutex_t m; int d; };

pthread_mutex_t m[2] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};
struct data *a[2], *b[2]; // One heap block is in a[0] and in b[1].
struct elem elems[2] = {{PTHREAD_MUTEX_INITIALIZER}, {PTHREAD_MUTEX_INITIALIZER}};

void *t_first(void *arg) {
  struct elem *first = elems;
  pthread_mutex_lock(&m[0]);
  a[0]->d++; // RACE!
  pthread_mutex_unlock(&m[0]);
  pthread_mutex_lock(&first->m);
  elems[1].d++; // RACE!
  pthread_mutex_unlock(&first->m);
  return NULL;
}

void *t_second(void *arg) {
  pthread_mutex_lock(&m[1]);
  b[1]->d++; // RACE!
  pthread_mutex_unlock(&m[1]);
  pthread_mutex_lock(&elems[1].m);
  elems[1].d++; // RACE!
  pthread_mutex_unlock(&elems[1].m);
  return NULL;
}

int main(void) {
  pthread_t id1, id2;
  struct data *x = calloc(1, sizeof(struct data));
  a[0] = x;
  b[1] = x;
  pthread_create(&id1, NULL, t_first, NULL);
  pthread_create(&id2, NULL, t_second, NULL);
  pthread_join(id1, NULL);
  pthread_join(id2, NULL);
  return 0;
}
