// PARAM: --enable ana.int.interval --set ana.base.structs.domain combined-sk --set ana.base.arrays.domain partitioned
// Branching on a pointer field in an array element meets the structs of the set domain, where the null pointer of one field meets the bottom address set of another.
// The result is an integer without values, which is below every address set and stands for no address.
#include <goblint.h>
#include <pthread.h>
#include <stddef.h>

struct entry {
  void *data;
  void *handler;
};

struct entry entries[2];
int g;

void *thread(void *arg) {
  int i;
  if (0 <= i && i < 2) {
    if (entries[i].handler) // RACE!
      __goblint_check(1); // reachable
    else
      __goblint_check(1); // reachable
    g = 1; // RACE!
  }
  return NULL;
}

int main(void) {
  int i;
  pthread_t id;
  entries[0].handler = NULL; // changes the representation of the array, but no value
  if (i < 0 || i >= 2)
    return 0;
  if (entries[i].handler)
    __goblint_check(0); // NOWARN (unreachable)
  __goblint_check(1); // reachable

  pthread_create(&id, NULL, thread, NULL);
  entries[1].handler = &g; // RACE!
  g = 2; // RACE!
  return 0;
}
