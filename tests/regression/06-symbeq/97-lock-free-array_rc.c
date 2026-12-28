// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks
// free writes the whole block, also the elements with other mutexes than the first one.
#include <pthread.h>
#include <stdlib.h>

struct elem {
  pthread_mutex_t m;
  int data;
};

void *t_fun(void *arg) {
  struct elem *p = arg;
  pthread_mutex_lock(&p->m);
  p->data++; // RACE!
  pthread_mutex_unlock(&p->m);
  return NULL;
}

int main(void) {
  struct elem *a = calloc(2, sizeof(struct elem));
  pthread_mutex_init(&a[0].m, NULL);
  pthread_mutex_init(&a[1].m, NULL);
  pthread_t id;
  pthread_create(&id, NULL, t_fun, &a[1]);
  pthread_mutex_lock(&a->m);
  free(a); // RACE!
  return 0;
}
