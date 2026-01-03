// nemu/src/monitor/etrace.c
#include <etrace.h>
#include <string.h>
#include <isa.h>
ETraceBuffer etrace_buf;
static int enable_etrace = 0;

void etrace_init(void) {
    memset(&etrace_buf, 0, sizeof(etrace_buf));
    enable_etrace = 1;
}

void etrace_enable(void) {
    printf("[etrace] 启用异常记录\n");
    enable_etrace = 1;
}

void etrace_disable(void) {
    printf("[etrace] 禁用异常记录\n");
    enable_etrace = 0;
}

int etrace_is_enabled(void) {
    return enable_etrace;
}

void etrace_record_entry(uint32_t cause, uint32_t pc, uint32_t epc) {
    if (!enable_etrace) return;
    if (etrace_buf.count >= ETRACE_BUFFER_SIZE) {
        etrace_buf.head = (etrace_buf.head + 1) % ETRACE_BUFFER_SIZE;
        etrace_buf.count--;
    }
    ETraceEntry *entry = &etrace_buf.buffer[etrace_buf.tail];
    entry->pc = pc;
    entry->cause = cause;
    entry->epc = epc;
    // entry->cycle = 0;  // 可以后面添加实际的cycle计数
    entry->type = 0;
    
    etrace_buf.tail = (etrace_buf.tail + 1) % ETRACE_BUFFER_SIZE;
    etrace_buf.count++;
}

void etrace_record_exit(uint32_t epc, uint32_t cause) {
    if (!enable_etrace) return;
    
    if (etrace_buf.count >= ETRACE_BUFFER_SIZE) {
        etrace_buf.head = (etrace_buf.head + 1) % ETRACE_BUFFER_SIZE;
        etrace_buf.count--;
    }
    
    ETraceEntry *entry = &etrace_buf.buffer[etrace_buf.tail];
    entry->pc = epc;
    entry->cause = cause;
    entry->epc = 0;
    // entry->cycle = 0;
    entry->type = 1;
    
    etrace_buf.tail = (etrace_buf.tail + 1) % ETRACE_BUFFER_SIZE;
    etrace_buf.count++;
}

int etrace_get_count(void) {
    return etrace_buf.count;
}

const ETraceEntry *etrace_get_entry(int index) {
    if (index < 0 || index >= etrace_buf.count) {
        return NULL;
    }
    
    int idx = (etrace_buf.head + index) % ETRACE_BUFFER_SIZE;
    return &etrace_buf.buffer[idx];
}

void etrace_dump(void) {
    int count = etrace_get_count();
    printf("=== Exception Trace (latest %d entries) ===\n", count);
    
    for (int i = 0; i < count; i++) {
        const ETraceEntry *e = etrace_get_entry(i);
        if (!e) break;
        
        printf("[%d] %s: cause=%d, pc=0x%08x, epc=0x%08x\n",
               i, e->type == 0 ? "ENTER" : "EXIT",
               e->cause, e->pc, e->epc);
    }
}

void etrace_clear(void) {
    memset(&etrace_buf, 0, sizeof(etrace_buf));
    printf("etrace cleared\n");
}