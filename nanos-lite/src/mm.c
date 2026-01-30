#include <memory.h>

static void *pf = NULL;
static uintptr_t brk = 0;

void* new_page(size_t nr_page) {
  return NULL;
}

#ifdef HAS_VME
static void* pg_alloc(int n) {
  return NULL;
}
#endif

void free_page(void *p) {
  panic("not implement yet");
}

/* The brk() system call handler. */
int mm_brk(uintptr_t new_brk) {
  if (brk == 0) {
    // 第一次调用，初始化 brk
    brk = ROUNDUP(heap.start, PGSIZE);
  }

  if (new_brk == 0) {
    return brk;
  }

  // 只支持向上增长
  if (new_brk > brk) {
    brk = new_brk;
  }

  return 0;
}


void init_mm() {
  pf = (void *)ROUNDUP(heap.start, PGSIZE);
  Log("free physical pages starting from %p", pf);

#ifdef HAS_VME
  vme_init(pg_alloc, free_page);
#endif
}
