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
//nemu/src/isa/riscv32/system/intr.c
#include <isa.h>
#include <etrace.h>

word_t isa_raise_intr(word_t NO, vaddr_t epc) {
#ifdef CONFIG_ETRACE
  printf("[etrace] 记录异常进入\n");
  etrace_record_entry(NO, cpu.pc, epc);
#endif
  cpu.mcause = NO;
  // 返回地址
  cpu.mepc = epc + 4;
  // // mtvec[1:0] = 模式 (0: Direct, 1: Vectored)
  // word_t mode = cpu.mtvec & 0x3;
  // word_t base = cpu.mtvec & ~0x3;
  // word_t vector_addr = base;
  
  // if (mode == 1) {
  //   vector_addr = base + (NO * 4);
  // }
  
  //   // 保存当前MIE到MPIE，清除MIE
  // word_t mpie = (cpu.mstatus >> 7) & 0x1;  // 原来的MIE
  // cpu.mstatus = (cpu.mstatus & ~(1 << 7)) | (mpie << 5);  // MIE=0, MPIE=old MIE
  // cpu.mstatus = (cpu.mstatus & ~(3 << 11)) | (3 << 11); 
  
  // // 调试信息
  // #ifdef CONFIG_ITRACE
  // printf("[intr] 异常号: %d, epc: 0x%08x, mtvec: 0x%08x, 跳转: 0x%08x\n",
  //        NO, epc, cpu.mtvec, vector_addr);
  // #endif
  
  return cpu.mtvec;
}

word_t isa_query_intr() {
  return INTR_EMPTY;
}
