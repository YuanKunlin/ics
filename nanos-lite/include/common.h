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

//ramdisk.c
size_t ramdisk_read(void *buf, size_t offset, size_t len);
size_t ramdisk_write(const void *buf, size_t offset, size_t len);
size_t get_ramdisk_size();

//device.c
size_t serial_write(const void *buf, size_t offset, size_t len) ;
size_t events_read(void *buf, size_t offset, size_t len);
size_t dispinfo_read(void *buf, size_t offset, size_t len);
size_t fb_write(const void *buf, size_t offset, size_t len);
void init_device();

#include "../src/syscall.h"
void do_syscall(Context *c);
#endif
