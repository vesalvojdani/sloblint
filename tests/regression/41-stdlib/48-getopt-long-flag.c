// getopt_long stores the value of an option that it finds through the option's flag pointer.
#include <getopt.h>
#include <goblint.h>

int verbose = 0;
int other = 0;

int main(void) {
  char *argv[] = {"prog", "--verbose", 0};
  struct option longopts[] = {
    {"file", required_argument, 0, 'f'},
    {"verbose", no_argument, &verbose, 1},
    {0, 0, 0, 0}
  };
  while (getopt_long(2, argv, "f:", longopts, 0) != -1) {}
  __goblint_check(verbose == 0); // UNKNOWN!
  if (verbose)
    __goblint_check(1); // reachable
  __goblint_check(other == 0);
  return 0;
}
