// SKIP PARAM: --set ana.activated[+] apron --set ana.activated[+] unassume --set witness.yaml.unassume 86-apron-unassume-atomic.yml
// Same as 20-apron-unassume-global, but atomic: both occurrences of i in the invariant are the value in one state.
#include <assert.h>
#include <stdatomic.h>

atomic_int i = 0;
int main() {
  while (i < 100) {
    i++;
  }
  assert(i == 100);
  return 0;
}
