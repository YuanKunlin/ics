#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

Context* __am_irq_handle(Context *c) {
  if (user_handler) {
    Event ev = {0};
    switch ((uint32_t)(c->mcause)) {
      case 11:
        printf("[__am_irq_handle] 识别为 EVENT_YIELD\n");
        ev.event = EVENT_YIELD; 
        break;
      default:
        printf("[__am_irq_handle] 未知中断/异常 mcause=%d\n", c->mcause);
        ev.event = EVENT_ERROR; break;
    }

    c = user_handler(ev, c);
    assert(c != NULL);
  }
  printf("[__am_irq_handle] 返回\n");
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  printf("cte_init: set mtvec to %x\n", __am_asm_trap);
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));
  // asm volatile("csrw mtvec, %0" : : "r"(0x80001400));
  // register event handler
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  return NULL;
}

void yield() {
  // printf("yield called\n");
#ifdef __riscv_e
  printf("yield returning a5\n");
  asm volatile("li a5, -1; ecall");
#else
  printf("yield returning a7\n");
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() {
  return false;
}

void iset(bool enable) {
}
