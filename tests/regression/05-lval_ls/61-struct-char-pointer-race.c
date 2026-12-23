// A char pointer to a struct can access all of its bytes, also if the struct starts with a char array.
#include <pthread.h>
#include <unistd.h>

struct slot {
  char name[8];
  int k;
};

struct slot a, b, c, d, e;

void fill(char *p, size_t n) {
  while (n--)
    *p++ = 0; // RACE!
}

void *worker(void *arg) {
  fill((char *) &a, sizeof(struct slot));
  read(0, (char *) &b, sizeof(struct slot)); // RACE!
  char *p = (char *) &c;
  for (size_t i = 0; i < sizeof(struct slot); i++)
    p[i] = 0; // RACE!
  p = (char *) &d;
  p[0] = 0; // RACE!
  const char *q = (char *) &e;
  char x = q[1]; // RACE!
  return NULL;
}

int main() {
  pthread_t id;
  pthread_create(&id, NULL, worker, NULL);
  a.k = 1; // RACE!
  b.k = 1; // RACE!
  c.name[1] = 1; // RACE!
  d.name[0] = 1; // RACE!
  e.name[1] = 1; // RACE!
  pthread_join(id, NULL);
  return 0;
}
