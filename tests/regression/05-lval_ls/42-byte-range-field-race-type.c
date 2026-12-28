#include <pthread.h>
#include <string.h>

// A library function that writes through a void pointer to a field of a structure of unknown address
// may write past that field, so it may race with accesses to any field of the structure.

struct I { int w; int x; int y; };
struct O { struct I i; int z; };

extern struct O *get(void);

void *t_fun(void *arg) {
  memset(&get()->i.y, 0, 8); // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  get()->z = 5; // RACE!
  pthread_join(id, NULL);
  return 0;
}
