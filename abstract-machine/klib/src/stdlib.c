#include <am.h>
#include <klib.h>
#include <klib-macros.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
static unsigned long int next = 1;

int rand(void) {
  // RAND_MAX assumed to be 32767
  next = next * 1103515245 + 12345;
  return (unsigned int)(next/65536) % 32768;
}

void srand(unsigned int seed) {
  next = seed;
}

int abs(int x) {
  return (x < 0 ? -x : x);
}

int atoi(const char* nptr) {
  int x = 0;
  while (*nptr == ' ') { nptr ++; }
  while (*nptr >= '0' && *nptr <= '9') {
    x = x * 10 + *nptr - '0';
    nptr ++;
  }
  return x;
}

void *malloc(size_t size) {
#if !(defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__))
  static uintptr_t addr = 0;
  
  // 初始化addr
  if (addr == 0) {
    addr = (uintptr_t)_heap.start;
    addr = (addr + 7) & ~7;
  }
  uintptr_t current = (addr + 7) & ~7;
  // 检查是否有足够空间
  if (addr + size > (uintptr_t)_heap.end) {
    return NULL;
  }
  
  void *allocated = (void *)addr;
  addr += size;
  
  return allocated;

#else
  panic("Not implemented");
#endif
  return NULL;
}

void free(void *ptr) {
}

#endif
