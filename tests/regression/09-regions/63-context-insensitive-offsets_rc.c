// PARAM: --enable ana.race.direct-arithmetic --set ana.activated[+] "'var_eq'" --set ana.activated[+] "'symb_locks'" --set ana.activated[+] "'region'" --set exp.region-offsets true --set ana.ctx_insens "['threadid','base','thread','threadflag','region','var_eq']"
// Regression for goblint/analyzer#1300: mismatched field/index suffixes must overlap even
// when the relevant analyses are context-insensitive.
#include <pthread.h>

struct cache_entry {
  int refs;
  pthread_mutex_t refs_mutex;
} cache[10];

void cache_entry_addref(struct cache_entry *entry) {
  pthread_mutex_lock(&entry->refs_mutex);
  entry->refs++; // RACE!
  pthread_mutex_unlock(&entry->refs_mutex);
}

void *worker(void *arg) {
  for (int i = 0; i < 10; i++)
    cache_entry_addref(&cache[i]);
  return 0;
}

int main(void) {
  for (int i = 0; i < 10; i++)
    pthread_mutex_init(&cache[i].refs_mutex, 0);

  pthread_t thread;
  pthread_create(&thread, 0, worker, 0);
  for (int i = 0; i < 10; i++)
    cache_entry_addref(&cache[i]);

  pthread_mutex_lock(&cache[4].refs_mutex);
  cache[5].refs++; // RACE!
  pthread_mutex_unlock(&cache[4].refs_mutex);
  return 0;
}
