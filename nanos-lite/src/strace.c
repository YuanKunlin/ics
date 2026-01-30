// nanos-lite/src/strace.c
#include <common.h>
#include <strace.h>
#include "syscall.h"
#include <stdio.h>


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
            printf("[strace] %s(fd=%d, buf=0x%08x, count=%d\n)",
                   name, arg0, arg1, arg2);
            // 可以进一步打印字符串内容
            if (arg0 == 1 && arg2 < 128) {  // stdout且长度合理
                printf(" \"");
                for (int i = 0; i < arg2 && i < 32; i++) {
                    char c = *(char*)arg1;
                    if (c >= 32 && c < 127) printf("%c", c);
                    else printf("\\x%02x", c);
                    arg1++;
                }
                if (arg2 > 32) printf("...");
                printf("\"");
            }
            break;
            
        case SYS_exit:
            printf("[strace] %s(code=%d\n)", name, arg0);
            break;
            
        case SYS_open:
            printf("[strace] %s(path=\"%s\", flags=0x%x, mode=0x%x\n)",
                   name, (char*)arg0, arg1, arg2);
            break;
            
        case SYS_brk:
            printf("[strace] %s(addr=0x%08x\n)", name, arg0);
            break;
            
        default:
            printf("[strace] %s(%d, %d, %d\n)", name, arg0, arg1, arg2);
            break;
    }
}

void strace_log_exit(uintptr_t retval) {
    printf(" = %d\n", retval);
}