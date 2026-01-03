#ifndef __ETRACE_H__
#define __ETRACE_H__
#include <common.h>

#define ETRACE_BUFFER_SIZE 1024

typedef struct {
    uint32_t pc;          // 异常发生时的PC
    uint32_t cause;       // 异常原因 (mcause)
    uint32_t epc;         // 异常返回地址 (mepc)
    uint64_t cycle;       // 时间戳（周期数）
    uint8_t type;         // 0=异常进入, 1=异常返回
} ETraceEntry;

typedef struct {
    ETraceEntry buffer[ETRACE_BUFFER_SIZE];
    int head;
    int tail;
    int count;
} ETraceBuffer;

void etrace_init();
void etrace_enable(void);
void etrace_disable(void);
int etrace_is_enabled(void);
void etrace_record_entry(uint32_t cause, uint32_t pc, uint32_t epc);
void etrace_record_exit(uint32_t epc, uint32_t cause);
void etrace_dump(void);
void etrace_clear(void);
int etrace_get_count(void);
const ETraceEntry *etrace_get_entry(int index);

#endif