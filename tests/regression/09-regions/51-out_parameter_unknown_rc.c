// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// A function stores a pointer to one of two globals through a pointer-to-pointer parameter into a
// variable that held a fresh block: the write goes to a shared global and races.
#include <pthread.h>
#include <stdlib.h>

extern int __VERIFIER_nondet_int(void);

int shared_one;
int shared_two;

static void set_pointer(int **out, int *value) {
  *out = value;
}

static void *worker(void *arg) {
  int *pointer = malloc(sizeof(*pointer));
  int *value = __VERIFIER_nondet_int() ? &shared_one : &shared_two;
  set_pointer(&pointer, value);
  *pointer = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  pthread_create(&thread, NULL, worker, NULL);

  int *pointer = malloc(sizeof(*pointer));
  int *value = __VERIFIER_nondet_int() ? &shared_one : &shared_two;
  set_pointer(&pointer, value);
  *pointer = 2; // RACE!
  pthread_join(thread, NULL);
  return 0;
}
