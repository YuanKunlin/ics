/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <cpu/cpu.h>
#include <cpu/ifetch.h>
#include <cpu/decode.h>
#include <cpu/difftest.h>
#include <locale.h>
// #include "../utils/disasm.c"(被直接声明函数取代)
#include "../../monitor/sdb/watchpoint.h"
#include "../isa/loongarch32r/local-include/reg.h"
/* The assembly code of instructions executed is only output to the screen
 * when the number of instructions executed is less than this value.
 * This is useful when you use the `si' command.
 * You can modify this value as you want.
 */
#define R(i) gpr(i)
#define MAX_INST_TO_PRINT 10
#define IRINGBUF_SIZE 16

//来自 disasm.c
void init_disasm();
void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);

#ifdef CONFIG_FTRACE
#include <utils/elf.h>

#define FTRACE_DEPTH 32

typedef struct {
  vaddr_t call_pc;
  vaddr_t func_addr;
  const char *func_name;
} FuncCall;

static struct {
  FuncCall stack[FTRACE_DEPTH];
  int top;
  bool enabled;
} ftrace;

void init_ftrace_system() {
  ftrace.top = -1;
  ftrace.enabled = false;
}

static void ftrace_push(vaddr_t call_pc, vaddr_t func_addr) {
  if (ftrace.top >= FTRACE_DEPTH - 1) {
    printf("Ftrace stack overflow!\n");
    return;
  }
    
  ftrace.top++;
  ftrace.stack[ftrace.top].call_pc = call_pc;
  ftrace.stack[ftrace.top].func_addr = func_addr;
  ftrace.stack[ftrace.top].func_name = find_function_name(func_addr);
    
  // 输出函数调用
  if (ftrace.stack[ftrace.top].func_name) {
    printf(FMT_WORD ": ", call_pc);
    for (int i = 0; i <= ftrace.top; i++) printf("  ");
    printf("call [%s  @" FMT_WORD "]\n", ftrace.stack[ftrace.top].func_name, func_addr);
  }
}

static void ftrace_pop(vaddr_t ret_pc) {
  if (ftrace.top < 0) return;
    
  if (ftrace.stack[ftrace.top].func_name) {
    printf(FMT_WORD ": ", ret_pc);
    for (int i = 0; i <= ftrace.top; i++) printf("  ");
    printf("ret [%s  @" FMT_WORD "]\n", 
       ftrace.stack[ftrace.top].func_name,
       ftrace.stack[ftrace.top].func_addr);
  }
    
  ftrace.top--;
}

// 检查是否是函数调用/返回
static void check_ftrace(Decode *s) {
  if (!ftrace.enabled) return;
    
  uint32_t inst = s->isa.inst;
  uint8_t opcode = BITS(inst, 6, 0);
  uint8_t funct3 = BITS(inst, 14, 12);
    
    // 检查 jal 指令（函数调用）
  if (opcode == 0x6f) { // jal
    vaddr_t target = s->pc + SEXT(BITS(inst, 31, 31) << 20 | 
                                   BITS(inst, 30, 21) << 1 | 
                                   BITS(inst, 20, 20) << 11 | 
                                   BITS(inst, 19, 12) << 12, 21);
        
    // 如果跳转目标是已知函数，记录调用
    const char *func_name = find_function_name(target);
    if (func_name) {
      ftrace_push(s->pc, target);
    }
  }
  // 检查 jalr 指令（函数返回或间接调用）
  else if (opcode == 0x67 && funct3 == 0x0) { // jalr
    int rd = BITS(inst, 11, 7);
    int rs1 = BITS(inst, 19, 15);
    word_t imm = SEXT(BITS(inst, 31, 20), 12);
        
    // 如果是 ret 指令 (jalr x0, x1, 0)
    if (rd == 0 && rs1 == 1 && imm == 0) {
      ftrace_pop(s->dnpc);
    }
    // 检查是否是函数调用
    else if (rd != 0) {
      word_t target = (R(rs1) + imm) & ~1;
      const char *func_name = find_function_name(target);
      if (func_name) {
        ftrace_push(s->pc, target);
      }
    }
  }
}

void display_ftrace() {
  if (ftrace.top < 0) {
    printf("Function call stack is empty.\n");
    return;
  }
    
  printf("Function call stack (%d frames):\n", ftrace.top + 1);
  for (int i = 0; i <= ftrace.top; i++) {
    printf("#%d " FMT_WORD " in %s\n", 
           i, ftrace.stack[i].func_addr,
           ftrace.stack[i].func_name ? ftrace.stack[i].func_name : "unknown");
  }
}

void enable_ftrace(bool enable) {
  ftrace.enabled = enable;
  printf("Function trace %s.\n", enable ? "enabled" : "disabled");
}

#endif

CPU_state cpu = {};
uint64_t g_nr_guest_inst = 0;
static uint64_t g_timer = 0; // unit: us
static bool g_print_step = false;

#ifdef CONFIG_ITRACE

typedef struct {
  vaddr_t pc;
  uint32_t inst;
  char disasm[64];
} IRingBufEntry;

static struct {
  IRingBufEntry entries[IRINGBUF_SIZE];
  int head;
  int count;
  bool enabled;
} iringbuf;

#endif

#ifdef CONFIG_ITRACE 

void init_iringbuf() {
  iringbuf.head = 0;
  iringbuf.count = 0;
  iringbuf.enabled = false;
  memset(iringbuf.entries, 0, sizeof(iringbuf.entries));
}

static void iringbuf_record(vaddr_t pc, uint32_t inst) {
  if (!iringbuf.enabled) return;

  IRingBufEntry *entry = &iringbuf.entries[iringbuf.head];
  entry->pc = pc;
  entry->inst = inst;
  
  // 使用现有的反汇编功能
  uint8_t code[4];
  *(uint32_t *)code = inst;
  disassemble(entry->disasm, sizeof(entry->disasm), pc, code, 4);
  
  // 更新环形缓冲区指针
  iringbuf.head = (iringbuf.head + 1) % IRINGBUF_SIZE;
  if (iringbuf.count < IRINGBUF_SIZE) {
    iringbuf.count++;
  }
}

#endif

void device_update();

static void trace_and_difftest(Decode *_this, vaddr_t dnpc) {
#ifdef CONFIG_ITRACE_COND
  if (ITRACE_COND) { log_write("%s\n", _this->logbuf); }
#endif
  if (g_print_step) { IFDEF(CONFIG_ITRACE, puts(_this->logbuf)); }
    
  IFDEF(CONFIG_WATCHPOINT, {
    if (check_watchpoints()) {
      nemu_state.state = NEMU_STOP;
      printf("Watchpoint triggered, execution paused.\n");
    }
  });

  IFDEF(CONFIG_DIFFTEST, difftest_step(_this->pc, dnpc));
}


static void exec_once(Decode *s, vaddr_t pc) {
  s->pc = pc;
  s->snpc = pc;
  isa_exec_once(s);
  cpu.pc = s->dnpc;

#ifdef CONFIG_ITRACE
  char *p = s->logbuf;
  p += snprintf(p, sizeof(s->logbuf), FMT_WORD ":", s->pc);
  int ilen = s->snpc - s->pc;
  int i;
  uint8_t *inst = (uint8_t *)&s->isa.inst;
#ifdef CONFIG_ISA_x86
  for (i = 0; i < ilen; i ++) {
#else
  for (i = ilen - 1; i >= 0; i --) {
#endif
    p += snprintf(p, 4, " %02x", inst[i]);
  }
  int ilen_max = MUXDEF(CONFIG_ISA_x86, 8, 4);
  int space_len = ilen_max - ilen;
  if (space_len < 0) space_len = 0;
  space_len = space_len * 3 + 1;
  memset(p, ' ', space_len);
  p += space_len;

  // void disassemble(char *str, int size, uint64_t pc, uint8_t *code, int nbyte);
  disassemble(p, s->logbuf + sizeof(s->logbuf) - p,
      MUXDEF(CONFIG_ISA_x86, s->snpc, s->pc), (uint8_t *)&s->isa.inst, ilen);
#endif

}

static void execute(uint64_t n) {
  Decode s;
  for (;n > 0; n --) {
#ifdef CONFIG_ITRACE
    if (iringbuf.enabled) {
      vaddr_t snpc = cpu.pc;
      uint32_t inst = inst_fetch(&snpc, 4);
      iringbuf_record(cpu.pc, inst);
    }
#endif

    exec_once(&s, cpu.pc);

#ifdef CONFIG_FTRACE
    check_ftrace(&s);
#endif

    g_nr_guest_inst ++;
    trace_and_difftest(&s, cpu.pc);
    if (nemu_state.state != NEMU_RUNNING) break;
    IFDEF(CONFIG_DEVICE, device_update());
  }
}

static void statistic() {
  IFNDEF(CONFIG_TARGET_AM, setlocale(LC_NUMERIC, ""));
#define NUMBERIC_FMT MUXDEF(CONFIG_TARGET_AM, "%", "%'") PRIu64
  Log("host time spent = " NUMBERIC_FMT " us", g_timer);
  Log("total guest instructions = " NUMBERIC_FMT, g_nr_guest_inst);
  if (g_timer > 0) Log("simulation frequency = " NUMBERIC_FMT " inst/s", g_nr_guest_inst * 1000000 / g_timer);
  else Log("Finish running in less than 1 us and can not calculate the simulation frequency");
}

void assert_fail_msg() {
  isa_reg_display();
  statistic();
}

/* Simulate how the CPU works. */
void cpu_exec(uint64_t n) {
  g_print_step = (n < MAX_INST_TO_PRINT);
  switch (nemu_state.state) {
    case NEMU_END: case NEMU_ABORT: case NEMU_QUIT:
      printf("Program execution has ended. To restart the program, exit NEMU and run again.\n");
      return;
    default: nemu_state.state = NEMU_RUNNING;
  }

  uint64_t timer_start = get_time();

  execute(n);

  uint64_t timer_end = get_time();
  g_timer += timer_end - timer_start;

  switch (nemu_state.state) {
    case NEMU_RUNNING: nemu_state.state = NEMU_STOP; break;

    case NEMU_END: case NEMU_ABORT:
      Log("nemu: %s at pc = " FMT_WORD,
          (nemu_state.state == NEMU_ABORT ? ANSI_FMT("ABORT", ANSI_FG_RED) :
           (nemu_state.halt_ret == 0 ? ANSI_FMT("HIT GOOD TRAP", ANSI_FG_GREEN) :
            ANSI_FMT("HIT BAD TRAP", ANSI_FG_RED))),
          nemu_state.halt_pc);
      // fall through
    case NEMU_QUIT: statistic();
  }
}

#ifdef CONFIG_ITRACE 

void display_iringbuf() {
  if (iringbuf.count == 0) {
    printf("Instruction ring buffer is empty.\n");
    return;
  }
  
  printf("Instruction ring buffer (%d/%d entries):\n", 
       iringbuf.count, IRINGBUF_SIZE);
    
  // 计算起始位置
  int start = iringbuf.head - iringbuf.count;
  if (start < 0) start += IRINGBUF_SIZE;
  
  for (int i = 0; i < iringbuf.count; i++) {
    int idx = (start + i) % IRINGBUF_SIZE;
    IRingBufEntry *entry = &iringbuf.entries[idx];
    printf("[%2d] " FMT_WORD ": %08x %s\n", 
           i, entry->pc, entry->inst, entry->disasm);
  }
}

void enable_iringbuf(bool enable) {
  iringbuf.enabled = enable;
  printf("Instruction ring buffer %s.\n", enable ? "enabled" : "disabled");
}

void clear_iringbuf() {
  init_iringbuf();
  printf("Instruction ring buffer cleared.\n");
}

bool get_iringbuf_status() {
  return iringbuf.enabled;
}

#endif