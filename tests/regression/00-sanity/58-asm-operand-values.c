// Values of inline assembly operands.
#include <stddef.h>
#include <goblint.h>

struct node { int value; struct node *next; };

int global;

int main(void) {
  int out = 0, inout = 0, mem = 0, mem_input = 0, mem_read = 0, in = 5, carry = 0, kept = 7;
  int array[4] = {0};
  struct { int a; int b; } s = {0, 0};
  int *p = &global, *q = NULL;

  __asm__ ("movl %1, %0" : "=r" (out) : "r" (in));
  __goblint_check(out == 0); // UNKNOWN!
  __goblint_check(in == 5);

  __asm__ ("addl %1, %0; setc %b2" : "+r" (inout), "+m" (mem), "=q" (carry) : : "cc");
  __goblint_check(inout == 0); // UNKNOWN!
  __goblint_check(mem == 0); // UNKNOWN!
  __goblint_check(carry == 0); // UNKNOWN!

  __asm__ ("movl $1, %0" : "=m" (array));
  __goblint_check(array[0] == 0); // UNKNOWN!
  __asm__ ("movl $1, %0" : "=m" (s.a));
  __goblint_check(s.a == 0); // UNKNOWN!
  __goblint_check(s.b == 0);

  __asm__ ("btsl $3, %0" : : "m" (mem_input) : "memory");
  __goblint_check(mem_input == 0); // UNKNOWN!
  __asm__ ("btl $3, %1; setc %b0" : "=q" (carry) : "m" (mem_read) : "memory");
  __goblint_check(mem_read == 0);

  __asm__ ("movq %1, %0" : "=r" (q) : "r" (p));
  __goblint_check(q == NULL); // UNKNOWN!

  // address of one output depends on another output
  struct node first, second = {1, NULL}, *n = &first;
  first.next = &second;
  __asm__ ("movq $0, %0; movl $2, %1" : "=&r" (n), "=r" (n->next->value));
  __goblint_check(second.value == 1); // UNKNOWN!

  // compiler barriers without instructions change nothing
  __asm__ volatile ("" : : : "memory");
  __asm__ ("" : "=r" (q) : "0" (p));
  __goblint_check(q == &global);
  __asm__ ("# hidden" : [x] "=r" (out) : "[x]" (kept));
  __goblint_check(out == 7);
  __asm__ ("" : "+r" (kept));
  __goblint_check(kept == 7);
  __asm__ ("" : : "m" (kept), "r" (&kept) : "memory");
  __goblint_check(kept == 7);
  return 0;
}
