// Objects of _Atomic type, which one thread accesses atomically and the other one not.
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

struct s {
  int f0;
  _Atomic int f1;
};

_Atomic int g1;
_Atomic int g2;
_Atomic int g3;
_Atomic int a[2];
struct s s1;
struct s s2;
struct s s3;
int dst;

void *t_fun(void *arg) {
  int *p = (int*) &g1;
  *p = 1; // RACE!
  memcpy(&dst, (void*) &g2, sizeof(int)); // RACE!
  int x = *(int*) &g3; // RACE!
  *((int*) a + 1) = 1; // RACE!
  memset(&s1, 0, sizeof(struct s)); // RACE!
  struct s s = s2; // RACE!
  struct s *h = arg;
  *(int*) &h->f1 = 1; // RACE!
  *(int*) &s3.f1 = 1; // RACE!
  return NULL;
}

int main(void) {
  struct s *h = malloc(sizeof(struct s));
  pthread_t id;
  pthread_create(&id, NULL, t_fun, h);
  g1 = 2; // RACE!
  g2 = 2; // RACE!
  g3 = 2; // RACE!
  a[1]++; // RACE!
  s1.f1++; // RACE!
  s2.f1++; // RACE!
  h->f1++; // RACE!
  int y = s3.f1; // RACE!
  pthread_join(id, NULL);
  return 0;
}
