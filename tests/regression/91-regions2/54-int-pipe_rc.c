// PARAM: --set ana.activated[+] region
// The address of p is sent through a pipe in an integer field.
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>
struct node { int v; struct node *next; long a; };
struct msg { long kind; unsigned long ptr; };
int fd[2];
void *t(void *arg) {
  struct msg r;
  if (read(fd[0], &r, sizeof(r)) == sizeof(r)) {
    struct node *q = (struct node *)r.ptr;
    q->v = 1; // RACE!
  }
  return 0;
}
int main(void) {
  pthread_t id;
  struct node *p = calloc(1, sizeof(struct node));
  struct msg m;
  pipe(fd);
  pthread_create(&id, 0, t, 0);
  m.kind = 1;
  m.ptr = (unsigned long)p;
  write(fd[1], &m, sizeof(m));
  p->v = 2; // RACE!
  pthread_join(id, 0);
  return 0;
}
