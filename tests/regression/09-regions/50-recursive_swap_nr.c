// PARAM: --set ana.activated[+] region
// Recursive calls reuse formal varinfos. Swapped actuals must be bound from a
// single caller snapshot instead of sequentially clobbering each other.
#include <pthread.h>
#include <stdlib.h>

int shared;

static int *second_after_swap(int *first, int *second, int depth) {
  if (depth)
    return second_after_swap(second, first, depth - 1);
  return second;
}

static void *t_fun(void *arg) {
  int *fresh = malloc(sizeof(*fresh));
  int *result = second_after_swap(fresh, &shared, 1);
  *result = 1; // NORACE
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, t_fun, NULL);

  int *fresh = malloc(sizeof(*fresh));
  int *result = second_after_swap(fresh, &shared, 1);
  *result = 2; // NORACE
  pthread_join(thread, NULL);
  return 0;
}
