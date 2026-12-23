// A mutex is unlocked at the same address but through other fields than it was locked.
#define _GNU_SOURCE
#include <pthread.h>
#include <stddef.h>
#include <unistd.h>
#include <goblint.h>
#ifdef __APPLE__
#define PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP PTHREAD_RECURSIVE_MUTEX_INITIALIZER
#endif

struct inner { pthread_mutex_t m; };
struct outer { struct inner in; int k; } s = { { PTHREAD_MUTEX_INITIALIZER } };
union { pthread_mutex_t m; struct { pthread_mutex_t m; int k; } in; } u = { PTHREAD_MUTEX_INITIALIZER };
struct left { int k; pthread_mutex_t m; } l = { 0, PTHREAD_MUTEX_INITIALIZER };
struct right { int k; pthread_mutex_t m; };
struct { struct { pthread_rwlock_t l; } in; int k; } rw = { { PTHREAD_RWLOCK_INITIALIZER } };
struct { struct inner in; int k; } rec = { { PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP } };
struct { pthread_mutex_t m1; pthread_mutex_t m2; } two = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
struct { int k; pthread_mutex_t m; } b = { 0, PTHREAD_MUTEX_INITIALIZER };
pthread_mutex_t a[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };

long in_struct, in_union, in_other_struct, in_rwlock, in_recursive_once, in_recursive, in_bytes, in_two, in_array, value;

void *t_fun(void *arg) {
  sleep(1);
  pthread_mutex_lock(&s.in.m);
  in_struct = 1; // RACE!
  __goblint_check(value == 0); // UNKNOWN!
  pthread_mutex_unlock(&s.in.m);
  pthread_mutex_lock(&u.m);
  in_union = 1; // RACE!
  pthread_mutex_unlock(&u.m);
  pthread_mutex_lock(&l.m);
  in_other_struct = 1; // RACE!
  pthread_mutex_unlock(&l.m);
  pthread_rwlock_wrlock(&rw.in.l);
  in_rwlock = 1; // RACE!
  pthread_rwlock_unlock(&rw.in.l);
  pthread_mutex_lock(&rec.in.m);
  in_recursive_once = 1; // NORACE
  in_recursive = 1; // RACE!
  pthread_mutex_unlock(&rec.in.m);
  pthread_mutex_lock(&b.m);
  in_bytes = 1; // RACE!
  pthread_mutex_unlock(&b.m);
  pthread_mutex_lock(&two.m2);
  in_two = 1; // NORACE
  pthread_mutex_unlock(&two.m2);
  pthread_mutex_lock(&a[1]);
  in_array = 1; // NORACE
  pthread_mutex_unlock(&a[1]);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);

  pthread_mutex_lock(&s.in.m);
  value = 1;
  pthread_mutex_unlock((pthread_mutex_t *) &s);
  in_struct = 2; // RACE!

  pthread_mutex_lock(&u.m);
  pthread_mutex_unlock(&u.in.m);
  in_union = 2; // RACE!

  pthread_mutex_lock(&l.m);
  pthread_mutex_unlock(&((struct right *) &l)->m);
  in_other_struct = 2; // RACE!

  pthread_rwlock_rdlock(&rw.in.l);
  pthread_rwlock_unlock((pthread_rwlock_t *) &rw);
  in_rwlock = 2; // RACE!

  pthread_mutex_lock(&rec.in.m);
  pthread_mutex_lock(&rec.in.m);
  pthread_mutex_unlock((pthread_mutex_t *) &rec);
  in_recursive_once = 2; // NORACE
  pthread_mutex_unlock((pthread_mutex_t *) &rec);
  in_recursive = 2; // RACE!

  pthread_mutex_lock(&b.m);
  pthread_mutex_unlock((pthread_mutex_t *) ((char *) &b + offsetof(__typeof__(b), m)));
  in_bytes = 2; // RACE!

  // Other mutexes in the same variable are still held.
  pthread_mutex_lock(&two.m1);
  pthread_mutex_lock(&two.m2);
  pthread_mutex_unlock((pthread_mutex_t *) &two);
  in_two = 2; // NORACE
  pthread_mutex_unlock(&two.m2);

  pthread_mutex_lock(&a[0]);
  pthread_mutex_lock(&a[1]);
  pthread_mutex_unlock(a);
  in_array = 2; // NORACE
  pthread_mutex_unlock(&a[1]);

  pthread_join(id, NULL);
  return 0;
}
