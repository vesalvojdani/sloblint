// CRAM
extern int __VERIFIER_nondet_int(void);

int main(void) {
  int x = -1;
  unsigned int u = 1;
  unsigned int v = __VERIFIER_nondet_int();
  v = v << 31;
  v = v << 1; // 0 modulo 2^32, which is not an unsigned int
  while (__VERIFIER_nondet_int()) {
    if (x > -1000 && x < 1000)
      x = __VERIFIER_nondet_int() ? -x : x - 2;
    u = u + 2;
  }
  return 0;
}
