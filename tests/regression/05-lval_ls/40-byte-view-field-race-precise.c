#include <pthread.h>
#include <stdlib.h>

// Accesses to different fields keep their own memory locations when their offsets fit the declared types,
// including fields of different elements of a heap block and accesses through a pointer to a smaller type.
// An access inside a flexible array member stays in it, as the array extends to the end of the block.

struct T { int x; int y; };
struct S { int a; int b; struct T t; char buf[8]; int arr[4]; };
struct S s;
struct S *heap;
struct F { int n; char d[]; };
struct F *flex;

void *t_fun(void *arg) {
  s.a = 1; // NORACE
  s.t.x = 1; // NORACE
  s.buf[1] = 1; // NORACE
  *(char *)&s.a = 1; // NORACE
  heap->a = 1; // NORACE
  heap[2].t.x = 1; // RACE (all elements of the block are one memory location)
  *(int *)&flex->d[4] = 1; // NORACE
  return NULL;
}

int main(void) {
  heap = malloc(4 * sizeof(struct S));
  flex = malloc(sizeof(struct F) + 16);
  if (!heap || !flex)
    return 1;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  s.b = 5; // NORACE
  s.t.y = 5; // NORACE
  s.arr[2] = 5; // NORACE
  heap[1].b = 5; // NORACE
  heap[0].t.x = 5; // RACE (all elements of the block are one memory location)
  flex->n = 5; // NORACE
  pthread_join(id, NULL);
  return 0;
}
