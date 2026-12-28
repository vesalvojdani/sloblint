// PARAM: --set ana.activated[+] var_eq --set ana.activated[+] taintPartialContexts --enable ana.sv-comp.functions
// A called function creates a thread that writes a variable of the caller, or is not defined.
#include <pthread.h>
#include <goblint.h>
extern int __VERIFIER_nondet_int();

int *global;
extern void unknown(void); // may write *global

void *t_fun(void *arg) {
  *(int *)arg = -1;
  return NULL;
}

void in_thread(int *p) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, p);
  pthread_join(id, NULL);
}

int main(void) {
  int x = __VERIFIER_nondet_int();
  int y = x;
  global = &x;
  __goblint_check(x == y);
  unknown();
  __goblint_check(x == y); // UNKNOWN!

  int z = __VERIFIER_nondet_int();
  y = z;
  __goblint_check(z == y);
  in_thread(&z);
  __goblint_check(z == y); // UNKNOWN!
  return 0;
}
