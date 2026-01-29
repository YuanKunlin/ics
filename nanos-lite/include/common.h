#ifndef __COMMON_H__
#define __COMMON_H__

/* Uncomment these macros to enable corresponding functionality. */
#define HAS_CTE
//#define HAS_VME
//#define MULTIPROGRAM
//#define TIME_SHARING
// #define CONFIG_STRACE

#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <debug.h>

size_t ramdisk_read(void *buf, size_t offset, size_t len);
size_t ramdisk_write(const void *buf, size_t offset, size_t len);
size_t get_ramdisk_size();

enum {
  SYS_exit = 0,
  SYS_yield = 1,
  SYS_open = 2,
  SYS_read = 3,
  SYS_write = 4,
  SYS_kill = 5,
  SYS_getpid = 6,
  SYS_close = 7,
  SYS_lseek = 8,
  SYS_brk = 9,
  SYS_fstat = 10,
  SYS_time = 11,
  SYS_signal = 12,
  SYS_execve = 13,
  SYS_fork = 14,
  SYS_link = 15,
  SYS_unlink = 16,
  SYS_wait = 17,
  SYS_times = 18,
  SYS_gettimeofday = 19
};

#endif
