// SKIP PARAM: --set ana.activated[+] apron --set ana.apron.domain octagon
// tzset sets the global timezone of the C library, and other functions do so as if they called it.
#include <time.h>
#include <goblint.h>

int main(void) {
  char buf[10];
  time_t t = 0;
  struct tm tm;

  // In glibc, gmtime and gmtime_r set it if they are the first of these functions to be called.
  timezone = 1;
  gmtime(&t);
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  gmtime_r(&t, &tm);
  __goblint_check(timezone == 1); // UNKNOWN!

  timezone = 1;
  tzset();
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  localtime(&t);
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  localtime_r(&t, &tm);
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  ctime(&t);
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  strftime(buf, sizeof(buf), "%Z", &tm);
  __goblint_check(timezone == 1); // UNKNOWN!
  timezone = 1;
  mktime(&tm);
  __goblint_check(timezone == 1); // UNKNOWN!

  timezone = 1;
  time(&t);
  __goblint_check(timezone == 1); // time does not set it
  return 0;
}
