// va_start, va_copy, va_arg and va_end do not read what the arguments held by a va_list point to.
// The v*printf functions do, but do not follow pointers any further.
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>

char text[] = "a";
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

struct node {
  struct node *next;
  int data;
} last = {NULL, 0}, first_node = {&last, 0};

void log_locked(const char *format, ...) {
  va_list ap, ap2;
  va_start(ap, format); // NORACE
  va_copy(ap2, ap); // NORACE
  pthread_mutex_lock(&mutex);
  vprintf(format, ap2); // NORACE
  pthread_mutex_unlock(&mutex);
  va_end(ap2); // NORACE
  va_end(ap); // NORACE
}

void log_unlocked(const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  vprintf(format, ap); // NORACE
  va_end(ap);
}

char *first(int n, ...) {
  va_list ap;
  va_start(ap, n); // NORACE
  char *s = va_arg(ap, char *); // NORACE
  va_end(ap); // NORACE
  return s;
}

void *t_fun(void *arg) {
  log_locked("%s\n", text);
  first(1, text);
  log_unlocked("%p\n", (void *) &first_node);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  pthread_mutex_lock(&mutex);
  text[0] = 'x'; // NORACE
  pthread_mutex_unlock(&mutex);
  last.data = 1; // NORACE
  pthread_join(id, NULL);
  return 0;
}
