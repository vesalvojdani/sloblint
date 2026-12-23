// SKIP PARAM: --set ana.activated[+] apron --set ana.apron.domain octagon
// lgamma sets the global signgam, getdate sets getdate_err, and error counts its calls in error_message_count.
#define _GNU_SOURCE
#include <math.h>
#include <time.h>
#include <goblint.h>

// not from error.h, which defines error as an inline function that calls an unknown one
extern unsigned int error_message_count;
void error(int status, int errnum, const char *format, ...);

int main(void) {
  signgam = 0;
  lgamma(-0.5);
  __goblint_check(signgam == 0); // UNKNOWN!

  getdate_err = 0;
  getdate("");
  __goblint_check(getdate_err == 0); // UNKNOWN!

  error_message_count = 0;
  error(0, 0, "message");
  __goblint_check(error_message_count == 0); // UNKNOWN!
  return 0;
}
