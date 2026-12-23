// PARAM: --set ana.activated[+] threadJoins --set ana.activated[+] threadDescendants --set ana.activated[+] mustlockHistory --set ana.activated[+] descendantLockset
// The mutex that is held when a thread is created is unlocked through a cast of the struct that contains it.
#include <pthread.h>
#include <unistd.h>

struct inner { pthread_mutex_t m; };
struct outer { struct inner in; int k; } s = { { PTHREAD_MUTEX_INITIALIZER } };
long global;

void *t1(void *arg) {
  sleep(1);
  pthread_mutex_lock(&s.in.m);
  global = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id1;
  pthread_mutex_lock(&s.in.m);
  pthread_create(&id1, NULL, t1, NULL);
  pthread_mutex_unlock((pthread_mutex_t *) &s);
  global = 2; // RACE!
  pthread_join(id1, NULL);
  return 0;
}
