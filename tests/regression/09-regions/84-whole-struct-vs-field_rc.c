// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// One thread assigns a whole struct, the other increments one of its fields, unlocked.
#include <pthread.h>
struct P { int first; int second; };
struct P shared;
void *t(void *arg) {
  shared.second++; // RACE!
  return 0;
}
int main(void) {
  struct P v = { 1, 2 };
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  shared = v; // RACE!
  pthread_join(id, 0);
  return 0;
}
