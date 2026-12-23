// SKIP PARAM: --set ana.activated[+] apron --set ana.apron.domain octagon
// getopt advances the global optind of the C library.
#include <unistd.h>
#include <goblint.h>

int main(void) {
  char *argv[] = {"prog", "-x", "a", "b", 0};
  int argc = 4;
  optind = 1;
  while (getopt(argc, argv, "x") != -1) {}
  __goblint_check(optind == 1); // UNKNOWN!
  if (argc - optind > 2)
    return 1;
  __goblint_check(1); // reachable
  return 0;
}
