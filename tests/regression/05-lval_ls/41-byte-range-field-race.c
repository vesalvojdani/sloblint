#include <pthread.h>
#include <string.h>

// An access that starts inside a sub-object but runs past its end may race with accesses to what follows,
// also when its type is not larger than the sub-object that encloses its start.

struct I { int w; int x; int y; };
struct O { struct I i; int z; };
_Alignas(8) struct O nested;

struct C { int c[3]; int b; };
_Alignas(8) struct C past_array;

struct Z { int n; char d[0]; };
struct W { struct Z z; char tail[16]; };
_Alignas(8) struct W zero_length;

struct O set;

void *t_fun(void *arg) {
  *(long long *)&nested.i.y = 1; // RACE!
  *(long long *)&past_array.c[2] = 1; // RACE!
  *(int *)&zero_length.z.d[0] = 1; // RACE!
  memset(&set.i.y, 0, 8); // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  nested.z = 5; // RACE!
  past_array.b = 5; // RACE!
  zero_length.tail[0] = 5; // RACE!
  set.z = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
