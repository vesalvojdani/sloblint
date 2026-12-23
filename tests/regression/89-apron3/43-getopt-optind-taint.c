// SKIP PARAM: --set ana.activated[+] apron --set ana.apron.domain octagon --set ana.activated[+] taintPartialContexts
// The caller takes optind from a function that calls getopt.
#include <unistd.h>
#include <goblint.h>

void parse(int argc, char **argv) {
  while (getopt(argc, argv, "x") != -1) {}
}

int main(void) {
  char *argv[] = {"prog", "-x", "a", "b", 0};
  optind = 1;
  parse(4, argv);
  __goblint_check(optind == 1); // UNKNOWN!
  return 0;
}
