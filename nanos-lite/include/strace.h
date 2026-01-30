// nanos-lite/include/strace.h
#ifndef __STRACE_H__
#define __STRACE_H__

#include <common.h>

// 全局开关
extern int strace_enabled;

// 初始化
void init_strace(void);

// 记录系统调用
void strace_log_enter(uintptr_t syscall_no, 
                      uintptr_t arg0, uintptr_t arg1, uintptr_t arg2);
void strace_log_exit(uintptr_t retval);

// 方便宏
#define STRACE_ENTER(no, a0, a1, a2) \
    if (!strace_enabled) printf("nonono!!!!!!!!!!!!!!!!!!!!!!!!!!!!\n");
#define STRACE_EXIT(ret) \
    if (strace_enabled) strace_log_exit(ret)

#endif