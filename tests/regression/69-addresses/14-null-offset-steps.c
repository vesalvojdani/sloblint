// PARAM: --enable ana.race.direct-arithmetic
// Different offsets from NULL and repeated steps from NULL.
#include <pthread.h>
#include <goblint.h>

struct s {
  long id;
  int from;
  int to;
} obj, obj2;

struct s *p; // NULL or &obj
struct s *p2; // NULL or &obj2
int members, two_steps, loop, recursion, threads;

void *members_fun(void *arg) {
  struct s *s = p;
  int *a = &s->from;
  int *b = &s->to;
  if (a != b)
    members = 1; // RACE!
  return NULL;
}

void *two_steps_fun(void *arg) {
  struct s *s = p;
  struct s *s2 = p2;
  int *a = &s->to;
  int *b = &s2->from;
  b++; // the same address as a if both pointers are NULL
  if (a == b)
    two_steps = 1; // RACE!
  return NULL;
}

void *loop_fun(void *arg) {
  char *c = NULL;
  while (c != (char *)10000)
    c++;
  loop = 1; // RACE!
  return NULL;
}

void count(char *c) {
  if (c < (char *)10000)
    count(c + 1); // NOCRASH
  else
    recursion = 1; // RACE!
}

void *recursion_fun(void *arg) {
  count(NULL);
  return NULL;
}

void *threads_fun(void *arg) {
  pthread_t id;
  if ((long)arg < 3)
    pthread_create(&id, NULL, threads_fun, (char *)arg + 1); // NOCRASH
  else
    threads = 1; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, members_fun, NULL);
  pthread_create(&id, NULL, two_steps_fun, NULL);
  pthread_create(&id, NULL, loop_fun, NULL);
  pthread_create(&id, NULL, recursion_fun, NULL);
  pthread_create(&id, NULL, threads_fun, NULL);
  p = &obj; // RACE!
  p2 = &obj2; // RACE!
  members = 2; // RACE!
  two_steps = 2; // RACE!
  loop = 2; // RACE!
  recursion = 2; // RACE!
  threads = 2; // RACE!
  return 0;
}
