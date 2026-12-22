// The block is accessed as void* by the unknown function and as struct cam*. Which of the types its variable gets must not matter for the race after loading.
#include <stdlib.h>
void request_irq(void (*handler)(void), void *data); // undefined
void register_driver(void (*probe)(void)); // undefined
struct cam { int registered; };
struct cam *irq_cam;

void handler(void) {
  if (irq_cam->registered) ; // RACE!
}

void probe(void) {
  void *p = malloc(sizeof(struct cam));
  request_irq(handler, p);
  ((struct cam *)p)->registered = 1; // RACE!
}

int main(void) {
  register_driver(probe);
  return 0;
}
