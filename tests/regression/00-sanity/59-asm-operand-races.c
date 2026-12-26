// Accesses of inline assembly operands.
#include <pthread.h>

int g_out, g_inout, g_reg_out, g_reg_inout, g_reg_in, g_in, g_array[4], g_bit;
int g_locked, g_locked_named, g_locked_plain, g_locked_flag, g_xchg, g_percpu, g_test, g_barrier;
int g_locked_repeated, g_locked_tied, g_repeated, g_loaded, g_unnamed, g_dialect, g_comment, g_flushed;

void *t_fun(void *arg) {
  int x;
  char c;
  // operands are read or written
  __asm__ volatile ("movl $1, %0" : "=m" (g_out)); // RACE!
  __asm__ volatile ("incl %0" : "+m" (g_inout)); // RACE!
  __asm__ volatile ("movl $1, %0" : "=r" (g_reg_out)); // RACE!
  __asm__ volatile ("incl %0" : "+r" (g_reg_inout)); // RACE!
  __asm__ volatile ("movl %1, %0" : "=r" (x) : "r" (g_reg_in)); // RACE!
  __asm__ volatile ("movl %1, %0" : "=r" (x) : "m" (g_in)); // RACE!
  __asm__ volatile ("movl %1, %0" : "=r" (x) : "m" (g_array)); // RACE!
  __asm__ volatile ("btsl $0, %0" : : "m" (g_bit) : "memory"); // RACE!
  __asm__ volatile ("{btsl %1, %0|bts %0, %1}" : : "m" (g_dialect), "r" (0) : "memory"); // RACE!
  __asm__ volatile ("btsl $0, %0 /* set, bit */" : : "m" (g_comment) : "memory"); // RACE!
  // atomic instructions do not race with each other, but with everything else
  __asm__ volatile ("lock incl %0" : "+m" (g_locked)); // NORACE
  __asm__ volatile ("1:\tlock; addl %1, %[v]" : [v] "+m" (g_locked_named) : "i" (1)); // NORACE
  __asm__ volatile ("lock; incl %0" : "+m" (g_locked_plain)); // RACE!
  __asm__ volatile ("lock; decl %0; sete %1" : "+m" (g_locked), "=m" (g_locked_flag)); // RACE!
  __asm__ volatile ("xchgl %0, %1" : "=r" (x), "+m" (g_xchg) : "0" (1)); // NORACE
  __asm__ volatile ("incl %%gs:%0" : "+m" (g_percpu)); // RACE!
  // the old value of an output as separate input
  __asm__ volatile ("lock; incl %0" : "=m" (g_locked_repeated) : "m" (g_locked_repeated)); // NORACE
  __asm__ volatile ("lock; incl %0" : "=m" (g_locked_tied) : "0" (g_locked_tied)); // NORACE
  __asm__ volatile ("incl %0" : "=m" (g_repeated) : "m" (g_repeated)); // RACE!
  // no writes
  __asm__ volatile ("btl $0, %1; setc %0" : "=q" (c) : "m" (g_test) : "memory"); // NORACE
  __asm__ volatile ("" : : "r" (&g_barrier) : "memory"); // NORACE
  __asm__ volatile ("movl %1, %0" : "=r" (x) : "m" (g_loaded) : "memory"); // NORACE
  __asm__ volatile ("mfence" : : "m" (g_unnamed) : "memory"); // NORACE
  __asm__ volatile ("clflush %0" : : "m" (g_flushed) : "memory"); // NORACE
  return NULL;
}

int main(void) {
  pthread_t id;
  int x;
  pthread_create(&id, NULL, t_fun, NULL);
  t_fun(NULL);
  g_in = 1; // RACE!
  g_reg_in = 1; // RACE!
  g_array[1] = 1; // RACE!
  x = g_locked_plain; // RACE!
  x = g_test; // NORACE
  g_barrier = 1; // NORACE
  return 0;
}
