// Accesses that are atomic because of the type of the lvalue, also if the object is allocated or not declared _Atomic.
#include <pthread.h>
#include <stdlib.h>

struct s {
  int f0;
  _Atomic int f1;
  _Atomic long f2[2][2];
};

int x;
struct s s1;
_Atomic int a[3];

int one(void) {
  return 1;
}

void inc(_Atomic int *p) {
  (*p)++; // NORACE
  p[0] += 2; // NORACE
}

void *t_fun(void *arg) {
  struct s *h = arg;
  *(_Atomic int*) &x = 1; // NORACE
  h->f1++; // NORACE
  h->f2[1][0] = one(); // NORACE
  s1.f1 = h->f1; // NORACE
  inc(&s1.f1);
  inc(a + 2);
  if (a[1]) // NORACE
    a[1] = one(); // NORACE
  return NULL;
}

int main(void) {
  struct s *h = calloc(1, sizeof(struct s));
  pthread_t id, id2;
  pthread_create(&id, NULL, t_fun, h);
  pthread_create(&id2, NULL, t_fun, h);
  t_fun(h);
  pthread_join(id, NULL);
  pthread_join(id2, NULL);
  return 0;
}
