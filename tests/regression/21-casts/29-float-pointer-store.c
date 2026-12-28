// PARAM: --enable ana.float.interval
// An object is written through a pointer to a floating-point type that is not its type, or the other way around.
// The write stores the bytes of the value.
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <goblint.h>

struct ints { int on; int data; };
struct floats { float f; int z; };

struct floats initialized = {1.0f, 3};

union floats_of_two_sizes { float f; double d; } either;

void set(float *out) { out[0] = 2.0f; }

int main(void) {
  __goblint_check(initialized.f == 1.0f);
  __goblint_check(initialized.z == 3);

  // a floating-point value in an integer
  struct ints s = {1, 2};
  *(float *) &s.on = 1.0f;
  __goblint_check(s.on == 1); // UNKNOWN!
  __goblint_check(s.data == 2);
  int i = 1;
  *(float *) &i = 1.0f;
  __goblint_check(i == 1); // UNKNOWN!
  int a[2] = {1, 1};
  *(double *) a = 1.0;
  __goblint_check(a[0] == 1); // UNKNOWN!

  // an integer in a floating-point value
  float f = 1.0f;
  *(int *) &f = 1;
  __goblint_check(f == 1.0f); // UNKNOWN!
  struct floats t = {0.0f, 3};
  *(int *) &t.f = 1;
  __goblint_check(t.f == 1.0f); // UNKNOWN!
  __goblint_check(t.z == 3);
  double d = 1.0;
  ((char *) &d)[7] = 0;
  __goblint_check(d == 1.0); // UNKNOWN!

  // a double in a float and the next member
  struct floats u = {1.0f, 3};
  *(double *) &u = 1.0;
  __goblint_check(u.f == 1.0f); // UNKNOWN!
  __goblint_check(u.z == 3); // UNKNOWN!

  // library functions
  int fd[2];
  float two = 2.0f, r = 1.0f;
  if (pipe(fd) == 0 && write(fd[1], (char *) &two, sizeof(two)) == sizeof(two)) {
    read(fd[0], (char *) &r, sizeof(r));
    __goblint_check(r == 1.0f); // UNKNOWN!
  }

  // the first member is a float
  struct floats v = {1.0f, 3};
  *(float *) &v = 2.0f;
  __goblint_check(v.f == 1.0f); // UNKNOWN!
  __goblint_check(v.z == 3);

  // The index counts bytes.
  struct floats two_floats[2] = {{1.0f, 3}, {2.0f, 3}};
  float *second = (float *) ((char *) two_floats + sizeof(struct floats));
  __goblint_check(*second == 1.0f); // UNKNOWN!
  __goblint_check(*second == 2.0f); // UNKNOWN

  // no cast
  float set_by_call = 1.0f;
  set(&set_by_call);
  __goblint_check(set_by_call == 2.0f);

  // a union of two floating-point types
  either.d = 1.0;
  *(float *) &either = 1.0f;
  __goblint_check(either.d == 1.0); // UNKNOWN!

  // a double seen as two floats
  double e = 1.0;
  ((float *) &e)[0] = 1.0f;
  __goblint_check(e == 1.0); // UNKNOWN!

  // allocated memory
  void *p = malloc(sizeof(float));
  if (p == NULL)
    return 0;
  *(int *) p = 1;
  *(float *) p = 1.0f;
  __goblint_check(*(int *) p == 1); // UNKNOWN!
  *(double *) (p = realloc(p, sizeof(double))) = 1.0;
  __goblint_check(*(double *) p == 1.0); // UNKNOWN (the type of an allocated object is not known)
  return 0;
}
