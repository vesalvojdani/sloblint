// PARAM: --enable ana.race.direct-arithmetic
// NULL plus the offset of a field or an index is not NULL, but no object is there either.
#include <pthread.h>
#include <stddef.h>
#include <goblint.h>

struct inner {
  int x;
  int y;
};

struct s {
  int a;
  int b;
  struct inner in;
} obj;

int arr[4];
struct s *p; // NULL or &obj
int *q; // NULL or arr
int other; // no pointer to this
int if_not_obj, if_not_arr, if_back_at_null;

void *access_fun(void *arg) {
  struct s *s = p;
  int *r = q;
  struct inner *in = &s->in;
  s->b = 1; // RACE!
  in->y = 1; // RACE!
  r[1] = 1; // RACE!
  return NULL;
}

void *value_fun(void *arg) {
  struct s *s = p;
  int *b = &s->b;
  int *r = q + 1;
  __goblint_check(b != NULL);
  if (b != &obj.b)
    if_not_obj = 1; // RACE!
  if (r != &arr[1])
    if_not_arr = 1; // RACE!
  if ((struct s *)((char *)b - offsetof(struct s, b)) == NULL)
    if_back_at_null = 1; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, access_fun, NULL);
  pthread_create(&id, NULL, value_fun, NULL);
  p = &obj; // RACE!
  q = arr; // RACE!

  obj.b = 2; // RACE!
  obj.in.y = 2; // RACE!
  arr[1] = 2; // RACE!
  if_not_obj = 2; // RACE!
  if_not_arr = 2; // RACE!
  if_back_at_null = 2; // RACE!
  other = 2; // NORACE
  return 0;
}
