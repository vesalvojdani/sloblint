// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
#include <pthread.h>

struct pair {
  int first;
  int second;
} shared;

int *first = &shared.first;
struct pair *through_first;

void *worker(void *arg) {
  through_first->second++; // RACE!
  return 0;
}

int main(void) {
  pthread_t thread;
  // A pointer to a struct and a pointer to its initial member have the same
  // address and may be converted back and forth.
  through_first = (struct pair *)first;
  pthread_create(&thread, 0, worker, 0);
  shared.second++; // RACE!
  return 0;
}
