// PARAM: --set ana.activated[+] useAfterFree
// vprintf reads the string that an argument held by a va_list points to.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

void log_message(const char *format, ...) {
  va_list ap;
  va_start(ap, format); // NOWARN
  vprintf(format, ap); // WARN (use after free)
  va_end(ap); // NOWARN
}

int main(void) {
  char *text = malloc(2);
  text[0] = 'a';
  text[1] = 0;
  free(text);
  log_message("%s %s\n", getenv("PATH"), text); // the first argument is an unknown pointer
  return 0;
}
