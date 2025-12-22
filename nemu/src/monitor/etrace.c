// nemu/src/monitor/etrace.c
#include <etrace.h>
#include <string.h>
#include <isa.h>
static ETraceBuffer etrace_buf;

void etrace_init() {
    memset(&etrace_buf, 0, sizeof(etrace_buf));
}

void etrace_record_entry(uint32_t cause, uint32_t pc, uint32_t epc) {
    if (etrace_buf.count >= ETRACE_BUFFER_SIZE) {
        // 缓冲区满，覆盖最旧的记录
        etrace_buf.head = (etrace_buf.head + 1) % ETRACE_BUFFER_SIZE;
        etrace_buf.count--;
    }
    
    ETraceEntry *entry = &etrace_buf.buffer[etrace_buf.tail];
    entry->pc = pc;
    entry->cause = cause;
    entry->epc = epc;
    // entry->cycle = cpu.cycle;  // 假设有cycle计数器
    entry->type = 0;  // 异常进入
    
    etrace_buf.tail = (etrace_buf.tail + 1) % ETRACE_BUFFER_SIZE;
    etrace_buf.count++;
}

void etrace_record_exit(uint32_t epc, uint32_t cause) {
    // 类似上面的实现，type=1表示异常返回
    ETraceEntry *entry = &etrace_buf.buffer[etrace_buf.tail];
    entry->pc = epc;      // 返回地址
    entry->cause = cause;
    entry->epc = 0;       // 返回时没有新的epc
    // entry->cycle = cpu.cycle;
    entry->type = 1;      // 异常返回
    
    // ... 更新缓冲区指针
}