// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] symb_locks
// A library function may write more than the element that its argument points to.
#include <pthread.h>
#include <string.h>

int a[4];
pthread_mutex_t m[4] = {PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER};

struct person {
  pthread_mutex_t m;
  char name[8];
  int age;
} person = {.m = PTHREAD_MUTEX_INITIALIZER};

void change(struct person *p, int i) {
  pthread_mutex_lock(&m[i]);
  a[i]++; // RACE!
  pthread_mutex_unlock(&m[i]);

  pthread_mutex_lock(&p->m);
  strcpy(p->name, "x"); // NORACE
  memset(&p->age, 0, sizeof(p->age)); // NORACE
  pthread_mutex_unlock(&p->m);
}

void *t_fun(void *arg) {
  change(arg, 2);
  return NULL;
}

int main(void) {
  struct person *p = &person;
  int i = 0;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, p);
  change(p, 1);
  pthread_mutex_lock(&m[i]);
  memset(&a[i], 0, 4 * sizeof(int)); // RACE!
  pthread_mutex_unlock(&m[i]);
  pthread_join(id, NULL);
  return 0;
}
