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
///home/ykl/ics2025/nemu/src/isa/riscv32/inst.c
#include "local-include/reg.h"
#include <cpu/cpu.h>
#include <cpu/ifetch.h>
#include <cpu/decode.h>
#include <etrace.h>

#define MSTATUS 0x300
#define MTVEC   0x305
#define MEPC    0x341
#define MCAUSE  0x342

#define R(i) gpr(i)
#define Mr vaddr_read
#define Mw vaddr_write

enum {
  TYPE_I, TYPE_U, TYPE_S,
  TYPE_N, TYPE_B,
};

#define src1R() do { *src1 = R(rs1); } while (0)
#define src2R() do { *src2 = R(rs2); } while (0)
#define immI() do { *imm = SEXT(BITS(i, 31, 20), 12); } while(0)
#define immU() do { *imm = SEXT(BITS(i, 31, 12), 20) << 12; } while(0)
#define immS() do { \
  *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7); \
  *imm = SEXT(*imm, 12); \
} while(0)
#define immB() do { \
    *imm = (SEXT(BITS(i, 31, 31), 1) << 12) | \
           (BITS(i, 30, 25) << 5) | \
           (BITS(i, 11, 8) << 1) | \
           (BITS(i, 7, 7) << 11); \
    *imm = SEXT(*imm, 13); \
} while(0)

static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2, word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);
  int rs2 = BITS(i, 24, 20);
  *rd     = BITS(i, 11, 7);
  switch (type) {
    case TYPE_I: src1R();          immI(); break;
    case TYPE_U:                   immU(); break;
    case TYPE_S: src1R(); src2R(); immS(); break;
    case TYPE_N: break;
    case TYPE_B: src1R(); src2R(); immB(); break;
    default: panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ... /* execute body */ ) { \
  int rd = 0; \
  word_t src1 = 0, src2 = 0, imm = 0; \
  decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type)); \
  __VA_ARGS__ ; \
}

  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc  , U, R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu    , I, R(rd) = Mr(src1 + imm, 1));
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb     , S, Mw(src1 + imm, 1, src2));

  INSTPAT("??????? ????? ????? 011 ????? 00100 11", sltiu  , I, R(rd) = ((uint32_t)src1 < (uint32_t)imm) ? 1 : 0;);
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi   , I, R(rd) = src1 + imm);
  INSTPAT("??????? ????? ????? ??? ????? 01101 11", lui    , U, R(rd) = imm);

  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal    , U, 
    uint32_t i = s->isa.inst;
    int32_t jal_imm = (SEXT(BITS(i, 31, 31), 1) << 20) |    // imm[20]
                      (BITS(i, 30, 21) << 1) |              // imm[10:1]  
                      (BITS(i, 20, 20) << 11) |             // imm[11]
                      (BITS(i, 19, 12) << 12);              // imm[19:12]
    jal_imm = SEXT(jal_imm, 21);                            // 符号扩展
    R(rd) = s->snpc; 
    s->dnpc = s->pc + jal_imm;
  );
  INSTPAT("??????? ????? ????? 000 ????? 11001 11", jalr   , I, 
    word_t target = (src1 + imm) & ~1;
    R(rd) = s->snpc;
    s->dnpc = target;
  );

  INSTPAT("??????? ????? ????? 110 ????? 00100 11", ori    , I, R(rd) = src1 | imm);
  INSTPAT("??????? ????? ????? 111 ????? 00100 11", andi   , I, R(rd) = src1 & imm);
  INSTPAT("??????? ????? ????? 100 ????? 00100 11", xori   , I, R(rd) = src1 ^ imm);
  
  INSTPAT("??????? ????? ????? 010 ????? 00100 11", slti   , I, R(rd) = ((int32_t)src1 < (int32_t)imm) ? 1 : 0;);
  INSTPAT("0000000 ????? ????? 001 ????? 00100 11", slli   , I, R(rd) = src1 << BITS(imm, 4, 0));
  INSTPAT("0000000 ????? ????? 101 ????? 00100 11", srli   , I, R(rd) = (uint32_t)src1 >> BITS(imm, 4, 0));
  INSTPAT("0100000 ????? ????? 101 ????? 00100 11", srai   , I, R(rd) = (int32_t)src1 >> BITS(imm, 4, 0));

  INSTPAT("??????? ????? ????? 101 ????? 00000 11", lhu    , I, R(rd) = Mr(src1 + imm, 2) & 0xFFFF);
  INSTPAT("??????? ????? ????? 001 ????? 00000 11", lh     , I, R(rd) = SEXT(Mr(src1 + imm, 2), 16));
  INSTPAT("??????? ????? ????? 001 ????? 01000 11", sh     , S, Mw(src1 + imm, 2, src2));
  INSTPAT("??????? ????? ????? 000 ????? 00000 11", lb     , I, R(rd) = SEXT(Mr(src1 + imm, 1), 8));
  INSTPAT("??????? ????? ????? 010 ????? 00000 11", lw     , I, R(rd) = Mr(src1 + imm, 4));
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw     , S, Mw(src1 + imm, 4, src2));

  INSTPAT("0000000 ????? ????? 000 ????? 01100 11", add    , S, R(rd) = src1 + src2);
  INSTPAT("0100000 ????? ????? 000 ????? 01100 11", sub    , S, R(rd) = src1 - src2);

  INSTPAT("0000001 ????? ????? 000 ????? 01100 11", mul    , S, R(rd) = (uint32_t)(src1 * src2));
  INSTPAT("0000001 ????? ????? 001 ????? 01100 11", mulh   , S, R(rd) = (uint32_t)(((int64_t)(int32_t)src1 * (int64_t)(int32_t)src2) >> 32););
  INSTPAT("0000001 ????? ????? 010 ????? 01100 11", mulhu  , S, R(rd) = (uint32_t)(((uint64_t)(uint32_t)src1 * (uint64_t)(uint32_t)src2) >> 32););
  INSTPAT("0000001 ????? ????? 011 ????? 01100 11", mulhsu , S, R(rd) = (uint32_t)(((int64_t)(int32_t)src1 * (uint64_t)(uint32_t)src2) >> 32););

  INSTPAT("0000001 ????? ????? 100 ????? 01100 11", div    , S, 
    if (src2 == 0) R(rd) = (uint32_t)(-1);
    else R(rd) = (uint32_t)((int32_t)src1 / (int32_t)src2);
  );
  INSTPAT("0000001 ????? ????? 101 ????? 01100 11", divu   , S, 
    if (src2 == 0) R(rd) = (uint32_t)(-1);
    else R(rd) = (uint32_t)((uint32_t)src1 / (uint32_t)src2);
  );
  INSTPAT("0000001 ????? ????? 110 ????? 01100 11", rem    , S, 
    if (src2 == 0) R(rd) = src1;
    else R(rd) = (uint32_t)((int32_t)src1 % (int32_t)src2);
  );
  INSTPAT("0000001 ????? ????? 111 ????? 01100 11", remu   , S, 
    if (src2 == 0) R(rd) = src1;
    else R(rd) = (uint32_t)((uint32_t)src1 % (uint32_t)src2);
  );

  INSTPAT("0000000 ????? ????? 111 ????? 01100 11", and    , S, R(rd) = src1 & src2);
  INSTPAT("0000000 ????? ????? 110 ????? 01100 11", or     , S, R(rd) = src1 | src2);
  INSTPAT("0000000 ????? ????? 100 ????? 01100 11", xor    , S, R(rd) = src1 ^ src2);

  INSTPAT("??????? ????? ????? 000 ????? 11000 11", beq    , B, if (src1 == src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 001 ????? 11000 11", bne    , B, if (src1 != src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 100 ????? 11000 11", blt    , B, if ((int32_t)src1 < (int32_t)src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 101 ????? 11000 11", bge    , B, if ((int32_t)src1 >= (int32_t)src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 110 ????? 11000 11", bltu   , B, if ((uint32_t)src1 < (uint32_t)src2) s->dnpc = s->pc + imm;);
  INSTPAT("??????? ????? ????? 111 ????? 11000 11", bgeu   , B, if ((uint32_t)src1 >= (uint32_t)src2) s->dnpc = s->pc + imm;);


  INSTPAT("0000000 ????? ????? 001 ????? 01100 11", sll    , S, R(rd) = src1 << (src2 & 0x1f));
  INSTPAT("0000000 ????? ????? 101 ????? 01100 11", srl    , S, R(rd) = (uint32_t)src1 >> (src2 & 0x1f));
  INSTPAT("0100000 ????? ????? 101 ????? 01100 11", sra    , S, R(rd) = (int32_t)src1 >> (src2 & 0x1f));

  INSTPAT("0000000 ????? ????? 010 ????? 01100 11", slt    , S, R(rd) = (int32_t)src1 < (int32_t)src2);
  INSTPAT("0000000 ????? ????? 011 ????? 01100 11", sltu   , S, R(rd) = (uint32_t)src1 < (uint32_t)src2);

  INSTPAT("0000000 00000 00000 000 00000 11100 11", ecall  , N, word_t vector = isa_raise_intr(11, s->pc);
    s->dnpc = vector;
    // printf("ecall at pc = 0x%08x, jump to 0x%08x\n", s->pc, vector);
);
  INSTPAT("??????? ????? ????? 010 ????? 11100 11", csrrs  , I, 
    if (imm == MSTATUS) {
      R(rd) = cpu.mstatus;
      cpu.mstatus |= src1;
    } else if (imm == MEPC) {
      R(rd) = cpu.mepc;
      cpu.mepc |= src1;
    } else if (imm == MCAUSE) {
      R(rd) = cpu.mcause;
      cpu.mcause |= src1;
    } else if (imm == MTVEC) {
      R(rd) = cpu.mtvec;
      cpu.mtvec |= src1;
    } else {
      panic("unsupported csr address 0x%x in csrrs", imm);
    }
  );
  INSTPAT("??????? ????? ????? 001 ????? 11100 11", csrrw  , I, 
    if (imm == MSTATUS) {
      word_t temp = cpu.mstatus;
      cpu.mstatus = src1;
      R(rd) = temp;
    } else if (imm == MEPC) {
      word_t temp = cpu.mepc;
      cpu.mepc = src1;
      R(rd) = temp;
    } else if (imm == MCAUSE) {
      word_t temp = cpu.mcause;
      cpu.mcause = src1;
      R(rd) = temp;
    } else if (imm == MTVEC) {
      word_t temp = cpu.mtvec;
      cpu.mtvec = src1;
      R(rd) = temp;
    } else {
      panic("unsupported csr address 0x%x in csrrw", imm);
    }
  );
  INSTPAT("0011000 00010 00000 000 00000 11100 11", mret   , N, 
#ifdef CONFIG_ETRACE
    printf("[etrace] 记录异常返回\n");
  etrace_record_exit(cpu.mepc, cpu.mcause);
#endif
    cpu.mstatus = (cpu.mstatus & ~0x8) | ((cpu.mstatus & 0x80) >> 4); // set MIE to MPIE
    s->dnpc = cpu.mepc;
  );

  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak , N, NEMUTRAP(s->pc, R(10))); // R(10) is $a0
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv    , N, INV(s->pc));
  INSTPAT_END();
  R(0) = 0; // reset $zero to 0

  return 0;
}

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(&s->snpc, 4);
  return decode_exec(s);
}
