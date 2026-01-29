#include <common.h>
#ifdef CONFIG_STRACE
#include <strace.h>
#endif

static Context* do_event(Event e, Context* c) {
  switch (e.event) {
    case EVENT_YIELD: {
#ifdef __riscv_e
      uintptr_t syscall_no = c->gpr[15];  // a5
#else
      uintptr_t syscall_no = c->gpr[17];  // a7
#endif
      if (syscall_no == SYS_yield){
        printf("[Nanos] Handling SYS_yield\n");
        c->gpr[10] = 0;  // a0 = 0 (RV32E)
      } else {
        panic("Unexpected syscall in EVENT_YIELD: %d", syscall_no);
      }
      break;
    }
    
    case EVENT_EXIT: {
      int exit_code = e.cause;  // 从 cause 字段获取退出码
      printf("[Nanos] SYS_exit called with code %d\n", exit_code);
      
      // 调用 halt 结束程序
      halt(exit_code);
      
      // halt 不会返回，这里只是保险
      break;
    }
    
    case EVENT_SYSCALL: {
      uintptr_t syscall_no = e.cause;
#ifdef __riscv_e
      uintptr_t arg0 = c->gpr[0];  // a0
      uintptr_t arg1 = c->gpr[1];  // a1
      uintptr_t arg2 = c->gpr[2];  // a2
#else
      uintptr_t arg0 = c->gpr[10]; // a0
      uintptr_t arg1 = c->gpr[11]; // a1
      uintptr_t arg2 = c->gpr[12]; // a2
#endif

#ifdef CONFIG_STRACE
      STRACE_ENTER(syscall_no, arg0, arg1, arg2);
#endif

      printf("[Nanos] System call: %d, args: %d, %d, %d\n", 
             syscall_no, arg0, arg1, arg2);
      
      uintptr_t ret = 0;
      printf("SYS_yield:%d ; SYS_write:%d ; SYS_exit:%d ; SYS_brk:%d\n",SYS_yield,SYS_write,SYS_exit,SYS_brk);
      switch (syscall_no) {
        case SYS_yield:  // 1
          printf("[Nanos] yield()\n");
          ret = 0;  // yield 无返回值，设为0
          break;
        case SYS_write: { // 4
          int fd = arg0;
          const char *buf = (const char *)arg1;
          size_t len = arg2;
          if (fd != 1) {
            ret = -1;
            printf("fd != 1\n");
            break;
          }
          printf("fd == 1\n");
          for (size_t i = 0; i < len; i++) {
            putch(buf[i]);
          }
          ret = len;
          break;
        }
        case SYS_exit:  // 0
          printf("[Nanos] exit(code=%d)\n", arg0);
          halt(arg0);
          break;

        case SYS_brk:  // 9
          printf("[Nanos] brk(increment=%d)\n", arg0);
          // TODO: 实现内存分配
          ret = 0;  // 暂时总是成功
          break;
          
        case SYS_gettimeofday:  // 19
          printf("[Nanos] gettimeofday()\n");
          // TODO: 返回当前时间
          ret = 0;
          break;
          
        default:
          printf("[Nanos] Unhandled syscall: %d\n", syscall_no);
          ret = -1;  // 暂时返回错误
          break;
      }
#ifdef CONFIG_STRACE
      STRACE_EXIT(ret);
#endif
#ifdef __riscv_e
      c->gpr[0] = ret;  // a0 = 返回值
#else
      c->gpr[10] = ret; // a0 = 返回值
#endif
      
      break;
    }
    
    default: 
      panic("[Nanos] Unhandled event ID = %d", e.event);
  }

  return c;
}

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
