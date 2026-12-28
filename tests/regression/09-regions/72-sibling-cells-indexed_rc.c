// PARAM: --set ana.activated[+] "'var_eq'"  --set ana.activated[+] "'symb_locks'"  --set ana.activated[+] "'region'"  --set exp.region-offsets true
// The thread t1 reaches a node from c.slot[j].next under c.m[j], t2 the same node from
// c.slot[j].prev without a lock: the accesses race.
#include <pthread.h>
#include <stdlib.h>
struct list_head { struct list_head *next, *prev; };
struct s { int datum; struct list_head list; };
#define entry(p) ((struct s *)((char *)(p) - (size_t)(&((struct s *)0)->list)))
static void list_add(struct list_head *new, struct list_head *head) {
  struct list_head *next = head->next;
  next->prev = new;
  new->next = next;
  new->prev = head;
  head->next = new;
}
static struct s *new_s(void) {
  struct s *p = malloc(sizeof(struct s));
  p->datum = 0;
  p->list.next = &p->list; p->list.prev = &p->list;
  return p;
}
struct cache { struct list_head slot[4]; pthread_mutex_t m[4]; } c;
int zero; // 0 at run time, unknown to the analysis (set from argc)
void *t1(void *arg) {
  int j = zero;
  pthread_mutex_lock(&c.m[j]);
  struct s *pos = entry(c.slot[j].next);
  pos->datum++; // RACE!
  pthread_mutex_unlock(&c.m[j]);
  return 0;
}
void *t2(void *arg) {
  int j = zero;
  struct s *pos = entry(c.slot[j].prev);
  pos->datum++; // RACE!
  return 0;
}
int main(int argc, char **argv) {
  zero = argc - 1;
  for (int i = 0; i < 4; i++) {
    c.slot[i].next = &c.slot[i]; c.slot[i].prev = &c.slot[i];
    pthread_mutex_init(&c.m[i], 0);
    list_add(&new_s()->list, &c.slot[i]);
  }
  pthread_t a, b;
  pthread_create(&a, 0, t1, 0);
  pthread_create(&b, 0, t2, 0);
  pthread_join(a, 0); pthread_join(b, 0);
  return 0;
}
