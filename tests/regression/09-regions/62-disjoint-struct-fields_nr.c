// PARAM: --set ana.activated[+] "'region'" --set exp.region-offsets true
#include <pthread.h>

struct pair {
  int first;
  int second;
} shared;

void *worker(void *arg) {
  shared.first++; // NORACE
  return 0;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, 0, worker, 0);
  shared.second++; // NORACE
  return 0;
}
