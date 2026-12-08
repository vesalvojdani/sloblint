// PARAM: --set ana.activated[+] region --set ana.activated[+] var_eq --set ana.activated[+] symb_locks
// main locks m[i] and reaches bucket i+1 of arr by integer arithmetic on the address of
// arr[i]; the thread writes bucket 1 under m[1].
#include <pthread.h>
#include <stdlib.h>
struct node { int v; };
struct T { struct node *head; } arr[2];
pthread_mutex_t m[2] = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_MUTEX_INITIALIZER };
void *t(void *x) {
  pthread_mutex_lock(&m[1]);
  arr[1].head->v = 1; // RACE!
  pthread_mutex_unlock(&m[1]);
  return 0;
}
int main(void) {
  for (int k = 0; k < 2; k++) arr[k].head = malloc(sizeof(struct node));
  pthread_t th; pthread_create(&th, 0, t, 0);
  int i = 0;
  pthread_mutex_lock(&m[i]);
  struct T *pa = &arr[i];
  unsigned long u = (unsigned long)pa + sizeof(struct T);
  struct T *pb = (struct T *)u;
  pb->head->v = 2; // RACE!
  pthread_mutex_unlock(&m[i]);
  pthread_join(th, 0);
  return 0;
}
