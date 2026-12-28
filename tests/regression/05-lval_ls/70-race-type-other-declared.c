// PARAM: --enable ana.race.direct-arithmetic --enable ana.race.different-types
// Variables that are accessed at other types than the declared ones through pointers with unknown targets,
// as in a memory pool or with -fno-strict-aliasing, and variables whose address is not taken.
#include <pthread.h>
#include <stdint.h>

struct header { int length; int kind; };
_Alignas(8) char pool[64];
struct sockaddr_like { unsigned short family; char data[14]; };
struct sockaddr_in_like { unsigned short family; unsigned short port; unsigned address; } address;
static int not_taken; // no pointer can point here
uintptr_t in_pool, in_address;

void *t_fun(void *arg) {
  struct header *p = (struct header *)(in_pool ^ 0x5a5aUL);
  p->kind = 1; // RACE!
  struct sockaddr_like *q = (struct sockaddr_like *)(in_address ^ 0x5a5aUL);
  q->family = 1; // RACE!
  return NULL;
}

int main(void) {
  in_pool = (uintptr_t)pool ^ 0x5a5aUL;
  in_address = (uintptr_t)&address ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pool[5] = 1; // RACE!
  address.family = 1; // RACE!
  not_taken = 1; // NORACE
  pthread_join(id, NULL);
  return 0;
}
