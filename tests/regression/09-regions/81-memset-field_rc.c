// PARAM: --set ana.activated[+] "'region'" --enable exp.region-offsets
// One thread memsets the whole struct starting at its first field, the other writes the second field, unlocked.
#include <pthread.h>
#include <string.h>
struct S { int a; int b; };
struct S s;
void *t(void *arg) {
  memset(&s.a, 0, sizeof s); // RACE! (covers s.b)
  return 0;
}
int main(void) {
  pthread_t id;
  pthread_create(&id, 0, t, 0);
  s.b = 5; // RACE!
  pthread_join(id, 0);
  return 0;
}
