// The start of the object around a member is not NULL if the pointer to the member is NULL. So it must not be freed then.
#include <stddef.h>
#include <stdlib.h>

struct list {
  struct list *next;
};

struct item {
  long id;
  struct list node;
};

int main(void) {
  int r; // rand
  struct item *i = malloc(sizeof(struct item));
  struct list *l = NULL;
  if (r)
    l = &i->node;
  free((char *)l - offsetof(struct item, node)); // WARN
  return 0;
}
