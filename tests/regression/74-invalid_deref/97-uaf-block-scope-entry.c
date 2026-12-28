//PARAM: --set ana.activated[+] useAfterFree
// An entry function and its argument, the address of a block-scoped struct, are kept
// in a heap record; the block ends; the entry then reads through the argument.
#include <stdlib.h>

struct args { long n; long s; };
struct task { void *(*fn)(void *); void *arg; };

static struct task *task_new(void *(*fn)(void *), void *arg) {
  struct task *k = malloc(sizeof *k);
  if (!k) exit(1);
  k->fn = fn;
  k->arg = arg;
  return k;
}

static void *loop(void *parameter) {
  struct args *a = (struct args *) parameter;
  return (void *) a->s; // WARN (assumption: the block of args has not ended, but it has)
}

static long run(long n, long s) {
  struct task *k;
  {
    struct args args = { .n = n, .s = s };
    k = task_new(loop, &args);
  }
  long r = (long) k->fn(k->arg);
  free(k);
  return r;
}

int main(void) {
  return (int) run(5, 3);
}
