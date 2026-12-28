// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// The thread argument is a struct whose field points to heap memory that main also writes.
#include <pthread.h>
#include <stdlib.h>
struct A { int *ptr; };
void *t(void *arg) {
  struct A *a = arg;
  *a->ptr = 1; // RACE!
  return 0;
}
int main(void) {
  struct A a;
  int *p = malloc(sizeof(int));
  if (!p) return 1;
  a.ptr = p;
  pthread_t id;
  pthread_create(&id, 0, t, &a);
  *p = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
