#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

Context* __am_irq_handle(Context *c) {
  // 添加详细打印
  // printf("\n========== __am_irq_handle 进入 ==========\n");
  
  // 1. 打印 Context 地址
  // printf("Context 指针: %p\n", c);
  
  // 2. 以32位字的形式打印 Context 内容
  uint32_t *ctx = (uint32_t*)c;
  // printf("前10个字的内容:\n");
  // for (int i = 0; i < 10; i++) {
    // printf("  ctx[%2d] = 0x%08x", i, ctx[i]);
    // if (i % 4 == 3) printf("\n");
  // }
  
  // 3. 尝试读取 mcause（假设在偏移32处）
  // 根据你的 OFFSET_CAUSE 定义计算
  int offset = 32;  // 假设 NR_REGS=32，mcause 在 gpr[32] 位置
  // printf("\n尝试读取 mcause (offset %d): 0x%08x (%d)\n", 
        //  offset, ctx[offset], ctx[offset]);
  
  // 4. 检查 user_handler
  if (user_handler) {
    // printf("user_handler 已注册: %p\n", user_handler);
    
    Event ev = {0};
    
    // 尝试根据 mcause 设置事件
    uint32_t mcause_val = ctx[offset];
    switch (mcause_val) {
      case 11:
        // printf("识别为 EVENT_YIELD (mcause=11)\n");
        ev.event = EVENT_YIELD;
        break;
      default:
        // printf("未知 mcause: %d，设为 EVENT_ERROR\n", mcause_val);
        ev.event = EVENT_ERROR;
        break;
    }
    
    c = user_handler(ev, c);
    // printf("user_handler 返回: %p\n", c);
  } else {
    // printf("错误: user_handler 未注册!\n");
  }
  
  // printf("========== __am_irq_handle 退出 ==========\n");
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context*(*handler)(Event, Context*)) {
  // initialize exception entry
  printf("cte_init: set mtvec to %x\n", __am_asm_trap);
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
  // printf("yield returning a5\n");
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
