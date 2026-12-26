// Accesses of fields through a pointer to an unknown target, where the field is below a cast or pointer arithmetic.
// READ_ONCE and WRITE_ONCE are as in Linux.
#include <pthread.h>
#include <string.h>

#define READ_ONCE(x) (*(const volatile __typeof__(x) *)&(x))
#define WRITE_ONCE(x, v) (*(volatile __typeof__(x) *)&(x) = (v))

struct dev {
  long id, written, read, both, guarded, only_read;
  struct { long state; } inner;
  void *pointer, *slot;
  long array[4], cleared[4], matrix[2][2], rows[2][2];
  char buffer[32];
};

extern struct dev *get_dev(void); // returns the same device to both threads
extern void **get_slot(void); // returns the address of the slot of this device

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void *t_fun(void *arg) {
  struct dev *d = get_dev();
  long i = d->id & 1; // NORACE
  long x;
  WRITE_ONCE(d->written, 1); // RACE!
  d->read = 1; // RACE!
  WRITE_ONCE(d->both, 1); // RACE!
  WRITE_ONCE(d->inner.state, 1); // RACE!
  WRITE_ONCE(d->pointer, NULL); // RACE!
  *(d->array + i) = 1; // RACE!
  memset(d->cleared + 1, 0, sizeof(long)); // RACE!
  *(d->matrix[i] + 1) = 1; // RACE!
  *(*(d->rows + i) + 1) = 1; // RACE!
  *((long *)d->buffer + 1) = 1; // RACE!
  WRITE_ONCE(*get_slot(), NULL); // RACE!
  x = READ_ONCE(d->only_read); // NORACE
  pthread_mutex_lock(&mutex);
  WRITE_ONCE(d->guarded, 1); // NORACE
  pthread_mutex_unlock(&mutex);
  return NULL;
}

int main(void) {
  pthread_t id;
  long x;
  void *p;
  pthread_create(&id, NULL, t_fun, NULL);
  struct dev *d = get_dev();
  x = d->written; // RACE!
  x = READ_ONCE(d->read); // RACE!
  x = READ_ONCE(d->both); // RACE!
  x = d->inner.state; // RACE!
  p = d->pointer; // RACE!
  x = d->array[0]; // RACE!
  x = *(d->cleared + 1); // RACE!
  x = d->matrix[0][1]; // RACE!
  x = d->rows[0][1]; // RACE!
  x = d->buffer[8]; // RACE!
  WRITE_ONCE(d->slot, d); // RACE! (only the type of the pointer is the same in both accesses)
  x = d->only_read; // NORACE
  pthread_mutex_lock(&mutex);
  x = READ_ONCE(d->guarded); // NORACE
  pthread_mutex_unlock(&mutex);
  pthread_join(id, NULL);
  return 0;
}
