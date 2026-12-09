// PARAM: --set ana.activated[+] region --set lib.activated[+] sv-comp
// A function sets a global pointer through a pointer-to-pointer parameter to one of two globals:
// the worker writes through it while main writes the second global, so the writes race.
#include <pthread.h>

extern int __VERIFIER_nondet_int(void);

int old_target;
int raced_target;
int *global_pointer;

static void choose_target(int **out) {
  *out = __VERIFIER_nondet_int() ? &old_target : &raced_target;
}

static void *worker(void *arg) {
  *global_pointer = 1; // RACE!
  return NULL;
}

int main(void) {
  pthread_t thread;
  global_pointer = &old_target;
  choose_target(&global_pointer);

  pthread_create(&thread, NULL, worker, NULL);
  raced_target = 2; // RACE!
  pthread_join(thread, NULL);
  return 0;
}
