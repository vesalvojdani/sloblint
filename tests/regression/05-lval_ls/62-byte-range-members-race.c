// An access at known bytes of a structure is an access to the members at these bytes, and to no others.
#include <pthread.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

struct S { int a; int b; int c; long d; };
struct S known, wide, elem_step, tail, head;
struct S *block;

union U { struct { int x; int y; } s; int i[2]; };
struct V { int n; union U u; } in_union;

struct T { int h; int from; int to; int last; } loop;

void *t_fun(void *arg) {
  *(int *)((char *)&known + offsetof(struct S, b)) = 1; // RACE!
  *(long long *)((char *)&wide + offsetof(struct S, b) + 4 - 8) = 1; // RACE!
  *(&elem_step.b + 1) = 1; // RACE!
  *((char *)&block[2] + offsetof(struct S, b)) = 1; // RACE!
  *((char *)&in_union + offsetof(struct V, u) + 4) = 1; // RACE!
  memset(&tail.b, 0, sizeof(int)); // RACE! (the size is not taken into account)
  memset(&head.b, 0, sizeof(int)); // NORACE
  int *p = &loop.from;
  for (int i = 0; i < 2; i++)
    p[i] = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t id;
  block = malloc(3 * sizeof(struct S));
  if (block == NULL)
    return 0;
  pthread_create(&id, NULL, t_fun, NULL);
  known.a = 2; // NORACE
  known.b = 2; // RACE!
  known.c = 2; // NORACE
  wide.a = 2; // RACE!
  wide.b = 2; // RACE!
  wide.c = 2; // NORACE
  elem_step.b = 2; // NORACE
  elem_step.c = 2; // RACE!
  block[2].a = 2; // NORACE
  block[2].b = 2; // RACE!
  block[2].c = 2; // NORACE
  in_union.n = 2; // NORACE
  in_union.u.s.x = 2; // TODO NORACE (the write by bytes is recorded for i[?], too, which stands for all elements)
  in_union.u.s.y = 2; // RACE!
  tail.d = 2; // RACE (the size is not taken into account)
  tail.b = 2; // RACE!
  head.a = 2; // NORACE
  loop.to = 2; // RACE!
  pthread_join(id, NULL);
  return 0;
}
