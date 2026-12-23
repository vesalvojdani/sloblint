// SKIP PARAM: --set ana.activated[+] apron --set ana.apron.domain octagon
// The program defines variables with the names of globals of the C library.
// getopt uses the optind of the program, but the time functions of glibc and musl use a timezone of their own.
#include <goblint.h>

typedef long time_t;
struct tm *localtime(const time_t *timer);
int getopt(int argc, char *const argv[], const char *optstring);

int optind = 1;
long timezone = 1;

int main(void) {
  char *argv[] = {"prog", "-x", "a", "b", 0};
  time_t t = 0;
  while (getopt(4, argv, "x") != -1) {}
  __goblint_check(optind == 1); // UNKNOWN!
  localtime(&t);
  __goblint_check(timezone == 1);
  return 0;
}
