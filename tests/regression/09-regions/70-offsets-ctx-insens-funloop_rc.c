// PARAM: --enable ana.race.direct-arithmetic --set ana.activated[+] "'var_eq'" --set ana.activated[+] "'symb_locks'" --set ana.activated[+] "'region'" --enable exp.region-offsets --set ana.ctx_insens "['base','threadid','threadflag','region','var_eq']"
// Each thread increments cache[i].refs under cache[i].refs_mutex, with region context-insensitive;
// main's increment of cache[5].refs under the lock of cache[4] races.
#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

struct cache_entry {
  int refs;
  pthread_mutex_t refs_mutex;
};

// Static initializers: pthread_mutex_init would add an unrelated assumption about recursive mutexes.
#define E { 0, PTHREAD_MUTEX_INITIALIZER }
struct cache_entry cache[10] = { E, E, E, E, E, E, E, E, E, E };

void cache_entry_addref(struct cache_entry *entry) {
  pthread_mutex_lock(&entry->refs_mutex);
  entry->refs++; // RACE!
  pthread_mutex_unlock(&entry->refs_mutex);
}

void *t_fun(void *arg) {
  int i;
  // Start after main, and reach cache[5] before the mutex of cache[4] that main releases after its increment.
  usleep(100000);
  for (i = 9; i >= 0; i--) cache_entry_addref(&cache[i]);
  return NULL;
}

int main() {
  int i;
  pthread_t t1;
  pthread_create(&t1, NULL, t_fun, NULL);
  for (i = 0; i < 10; i++) cache_entry_addref(&cache[i]);

  pthread_mutex_lock(&cache[4].refs_mutex);
  cache[5].refs++; // RACE!
  pthread_mutex_unlock(&cache[4].refs_mutex);
  pthread_join(t1, NULL);
  return 0;
}
