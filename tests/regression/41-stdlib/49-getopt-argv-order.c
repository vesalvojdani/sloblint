// PARAM: --set ana.base.arrays.domain unroll --set ana.base.arrays.unrolling-factor 4
// getopt reorders the elements of argv, such that the operands come last.
#include <unistd.h>
#include <goblint.h>

int main(void) {
  char operand[] = "a", option[] = "-x";
  char *argv[] = {"prog", operand, option, 0};
  while (getopt(3, argv, "x") != -1) {}
  __goblint_check(argv[1] == operand); // UNKNOWN!
  if (argv[1] != operand)
    __goblint_check(1); // reachable
  return 0;
}
