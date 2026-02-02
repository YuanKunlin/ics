#include <common.h>
#include <memory.h>
#ifdef CONFIG_STRACE
#include <strace.h>
#endif
#include "syscall.h"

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
    case EVENT_SYSCALL:
      do_syscall(c);
      break;
    default: 
      panic("[Nanos] Unhandled event ID = %d", e.event);
  }

  return c;
}

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
