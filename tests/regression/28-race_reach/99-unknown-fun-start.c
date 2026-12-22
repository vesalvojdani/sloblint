// The start routine of the thread has an unknown value: both blocks come from one allocation site and have different types.
#include <pthread.h>
#include <stdlib.h>

struct settings { int *name; long size; };
struct thread { void *(*run)(void *); };

int g;

void *plain(size_t n) { return malloc(n); }
void *(*allocate)(size_t) = plain;

void *body(void *arg) {
  g = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  struct settings *s = allocate(sizeof(*s));
  struct thread *t = allocate(sizeof(*t));
  if (!s || !t)
    return 0;
  s->size = 1;
  t->run = body;
  pthread_create(&id, NULL, t->run, NULL);
  g = 2; // RACE!
  pthread_join(id, NULL);
  return 0;
}
