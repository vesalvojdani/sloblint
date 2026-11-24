//PARAM: --set ana.activated[+] useAfterFree
// A producer hands the address of a block-scoped payload to its consumer, which keeps it
// in a heap record; the block ends while the producer's frame is live; the consumer reads
// through the kept pointer on the next call.
#include <stdlib.h>

struct put { long new_value; };
struct state { void *kept; long sink; };

static void put(struct state *st, struct put *payload) { st->kept = payload; }

static void get(struct state *st) {
  struct put *k = st->kept;
  if (k)
    st->sink = k->new_value; // WARN (assumption: the block of payload has not ended, but it has)
}

static void produce(struct state *st, long n) {
  while (n > 0) {
    {
      struct put payload = { n - 1 };
      put(st, &payload);
    }
    get(st);
    n--;
  }
}

int main(void) {
  struct state *st = malloc(sizeof *st);
  if (!st) return 1;
  st->kept = 0;
  st->sink = 0;
  produce(st, 5);
  long r = st->sink;
  free(st);
  return (int) r;
}
