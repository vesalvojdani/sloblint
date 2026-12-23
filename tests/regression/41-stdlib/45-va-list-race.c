// The v*printf functions read the strings that the arguments held by a va_list point to.
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>

char direct[16] = "a", passed[16] = "b", copied[16] = "c", stored[16] = "d", pointed[16] = "e";

void log_direct(const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  vprintf(format, ap); // RACE!
  va_end(ap);
}

void vlog(const char *format, va_list ap) {
  char buffer[10];
  vsnprintf(buffer, sizeof(buffer), format, ap); // RACE!
}

void log_passed(const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  vlog(format, ap);
  va_end(ap);
}

void log_copied(const char *format, ...) {
  va_list ap, ap2;
  va_start(ap, format);
  va_copy(ap2, ap);
  vfprintf(stderr, format, ap2); // RACE!
  va_end(ap2);
  va_end(ap);
}

struct message {
  const char *format;
  va_list args;
};

void log_message(struct message *m) {
  vprintf(m->format, m->args); // RACE!
}

void log_stored(const char *format, ...) {
  struct message m;
  m.format = format;
  va_start(m.args, format);
  log_message(&m);
  va_end(m.args);
}

void vlog_pointer(const char *format, va_list *ap) {
  vprintf(format, *ap); // RACE!
}

void log_pointed(const char *format, ...) {
  va_list ap;
  va_start(ap, format);
  vlog_pointer(format, &ap);
  va_end(ap);
}

void *t_fun(void *arg) {
  log_direct("%d %s\n", 1, direct);
  log_passed("%s\n", passed);
  log_copied("%s\n", copied);
  log_stored("%s\n", stored);
  log_pointed("%s\n", pointed);
  return NULL;
}

int main(void) {
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  direct[0] = 'x'; // RACE!
  passed[0] = 'x'; // RACE!
  copied[0] = 'x'; // RACE!
  stored[0] = 'x'; // RACE!
  pointed[0] = 'x'; // RACE!
  pthread_join(id, NULL);
  return 0;
}
