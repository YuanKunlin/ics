// nanos-lite/src/strace.c
#include <common.h>
#include <strace.h>
#include "syscall.h"
#include <stdio.h>
#include <fs.h>

static void print_fd(int fd) {
  const char *name = fs_fd_name(fd);
  if (name) {
    printf("%d<%s>", fd, name);
  } else {
    printf("%d", fd);
  }
}

int strace_enabled = 0;  // 默认关闭

void init_strace(void) {
    strace_enabled = 1;  // 暂时默认开启
}

// 系统调用号转名字
static const char *syscall_name(uintptr_t no) {
    switch (no) {
        case SYS_exit:    return "exit";
        case SYS_yield:   return "yield";
        case SYS_write:   return "write";
        case SYS_read:    return "read";
        case SYS_open:    return "open";
        case SYS_close:   return "close";
        case SYS_brk:     return "brk";
        case SYS_gettimeofday: return "gettimeofday";
        default:          return "unknown";
    }
}

void strace_log_enter(uintptr_t syscall_no, uintptr_t arg0, uintptr_t arg1, uintptr_t arg2) {
    printf("[STRACE ENTER CALLED]\n");

    const char *name = syscall_name(syscall_no);
    
    switch (syscall_no) {
        case SYS_write:
            printf("[strace] write(");
            print_fd(arg0);
            printf(", 0x%08x, %d)", arg1, arg2);
            break;
            
        case SYS_exit:
            printf("[strace] %s(code=%d\n)", name, arg0);
            break;
            
        case SYS_open:
            printf("[strace] open(\"%s\", %d, %d)",(char *)arg0, arg1, arg2);
            break;
            
        case SYS_brk:
            printf("[strace] %s(addr=0x%08x\n)", name, arg0);
            break;
            
        case SYS_lseek:
            printf("[strace] lseek(");
            print_fd(arg0);
            printf(", %d, %d)", arg1, arg2);
            break;
        
        case SYS_read:
            printf("[strace] read(");
            print_fd(arg0);
            printf(", 0x%08x, %d)", arg1, arg2);
            break;

        case SYS_close:
            printf("[strace] close(");
            print_fd(arg0);
            printf(")");
            break;

        default:
            printf("[strace] %s(%d, %d, %d\n)", name, arg0, arg1, arg2);
            break;
    }
}

void strace_log_exit(uintptr_t retval) {
    printf(" = %d\n", retval);
}