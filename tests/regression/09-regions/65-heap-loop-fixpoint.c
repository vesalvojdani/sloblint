// PARAM: --set ana.activated[+] region --enable ana.sv-comp.functions
// FIXPOINT
// Heap blocks allocated in a loop, one of them possibly stored in a global: the analysis
// reaches a fixpoint.
#include <stdlib.h>
#include <goblint.h>

int __VERIFIER_nondet_int();

typedef struct { void *opaque; } job_t;
typedef struct { job_t *queue; } ctx_t;

ctx_t *ctx_global;

ctx_t *create(size_t n) {
  ctx_t *c = malloc(sizeof(ctx_t));
  c->queue = malloc(n * sizeof(job_t));
  if (__VERIFIER_nondet_int())
    ctx_global = c;
  return c;
}

int main() {
  for (int i = 0; i < 3; i++) {
    ctx_t *m = create(10);
  }
  __goblint_check(1); // reachable
  return 0;
}
