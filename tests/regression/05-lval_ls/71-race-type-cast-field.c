// A field that is accessed at another type has only this type in common with the other access.
#include <pthread.h>
#include <stdint.h>

struct node { struct node *next; int value; } node;
uintptr_t hidden;

void *t_fun(void *arg) {
  struct node *p = (struct node *)(hidden ^ 0x5a5aUL);
  *(void **)&p->next = 0; // RACE!
  return NULL;
}

int main(void) {
  hidden = (uintptr_t)&node ^ 0x5a5aUL;
  pthread_t id;
  pthread_create(&id, NULL, t_fun, NULL);
  void **q = (void **)(hidden ^ 0x5a5aUL);
  *q = 0; // RACE!
  pthread_join(id, NULL);
  return 0;
}
