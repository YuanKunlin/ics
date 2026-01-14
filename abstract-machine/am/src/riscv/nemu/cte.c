#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

Context* __am_irq_handle(Context *c) {
  if (user_handler) {
    Event ev = {0};
    switch (c->mcause) { 
      case 11:{
#ifdef __riscv_e
        uintptr_t syscall_no = c->gpr[15];  // a5 for RV32E
#else
        uintptr_t syscall_no = c->gpr[17];  // a7 for RV32I
#endif
        uintptr_t arg0 = c->gpr[10]; // a0
        // printf("[CTE] Syscall: %d, arg0=%d\n", syscall_no, arg0);
        switch (syscall_no){
          case 1:  // SYS_yield = 1
            printf("[CTE] 识别为 EVENT_YIELD\n");
            ev.event = EVENT_YIELD;
            break;
          case 0:  // SYS_exit = 0
            printf("[CTE] 识别为 EVENT_EXIT\n");
            ev.event = EVENT_EXIT;
            ev.cause = arg0;
            break;
          default:
            printf("[CTE] 识别为 EVENT_SYSCALL (syscall=%u)\n", syscall_no);
            ev.event = EVENT_SYSCALL;
            ev.cause = syscall_no;  // 保存系统调用号
            break;
        }
        break;
      }
      default:
        printf("[__am_irq_handle] 未知中断/异常 mcause=%u\n", c->mcause);
        ev.event = EVENT_ERROR; break;
    }

    c = user_handler(ev, c);
    assert(c != NULL);
  }
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  // printf("cte_init: set mtvec to %x\n", __am_asm_trap);
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));
  // register event handler
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  return NULL;
}

void yield() {
#ifdef __riscv_e
  printf("yield returning a5\n");
  asm volatile("li a5, -1; ecall");
#else
  // printf("yield returning a7\n");
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  return false;
}

void iset(bool enable) {
}
