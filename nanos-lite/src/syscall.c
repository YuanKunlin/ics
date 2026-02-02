#include <common.h>
#include "syscall.h"
#include <memory.h>
#include <fs.h>
void do_syscall(Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;


  Log("syscall %d", a[0]);
  printf("1\n");
  // uintptr_t syscall_no = c->GPR1;
  // uintptr_t arg0 = c->GPR2;
  // uintptr_t arg1 = c->GPR3;
  // uintptr_t arg2 = c->GPR4;
  uintptr_t ret = 0;
  switch (a[0]) {
    case SYS_exit: 
      halt(a[1]); 
      break;
    
    case SYS_yield:
      ret = 0;
      break;
    case SYS_open:
      c->GPRx = fs_open((const char *)a[1], a[2], a[3]);
      break;

    case SYS_read:
      c->GPRx = fs_read(a[1], (void *)a[2], a[3]);
      break;

    case SYS_write:
      c->GPRx = fs_write(a[1], (const void *)a[2], a[3]);
      break;

    case SYS_lseek:
      c->GPRx = fs_lseek(a[1], a[2], a[3]);
      break;

    case SYS_close:
      c->GPRx = fs_close(a[1]);
      break;

    case SYS_brk:
      ret = mm_brk(a[1]);
      break;

    case SYS_gettimeofday:
      ret = 0;
      break;

    case SYS_getpid:
      ret = 1;
      break;

    case SYS_fstat:
    case SYS_time:
    case SYS_signal:
    case SYS_execve:
    case SYS_fork:
    case SYS_link:
    case SYS_unlink:
    case SYS_wait:
    case SYS_times:
      ret = -1;  // 明确返回失败
      break;
  
    default: panic("Unhandled syscall ID = %d", a[0]);
  }
  c->GPRx = ret; // a0 返回值
}
