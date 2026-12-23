// A va_list that is read through a pointer holds the same arguments.
#include <stdarg.h>
#include <goblint.h>

void set(va_list *ap) {
  int *p = va_arg(*ap, int *);
  *p = 1;
}

void set_first(int n, ...) {
  va_list ap;
  va_start(ap, n);
  set(&ap);
  va_end(ap);
}

int main(void) {
  int a = 0;
  set_first(1, &a);
  __goblint_check(a == 1);
  return 0;
}
