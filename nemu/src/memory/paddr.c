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

#include <memory/host.h>
#include <memory/paddr.h>
#include <device/mmio.h>
#include <isa.h>

#if   defined(CONFIG_PMEM_MALLOC)
static uint8_t *pmem = NULL;
#else // CONFIG_PMEM_GARRAY
static uint8_t pmem[CONFIG_MSIZE] PG_ALIGN = {};
#endif

#ifdef CONFIG_MTRACE
#define MTRACE_BUF_SIZE 64

typedef struct {
  vaddr_t addr;
  uint32_t data;
  uint8_t len;
  bool is_write;
  vaddr_t pc;
} MTraceEntry;

static struct {
  MTraceEntry entries[MTRACE_BUF_SIZE];
  int head;
  int count;
} mtrace_buf;

void init_mtrace() {
  mtrace_buf.head = 0;
  mtrace_buf.count = 0;
}

static bool mtrace_cond(paddr_t addr) {
#ifdef CONFIG_MTRACE_COND
  return (addr >= CONFIG_MTRACE_START && addr < CONFIG_MTRACE_END);
#else
  return true;
#endif
}

static void mtrace_record(paddr_t addr, uint32_t data, uint8_t len, bool is_write) {
  if (!mtrace_cond(addr) || mtrace_buf.count >= MTRACE_BUF_SIZE) return;
    
  MTraceEntry *entry = &mtrace_buf.entries[mtrace_buf.head];
  entry->addr = addr;
  entry->data = data;
  entry->len = len;
  entry->is_write = is_write;
  entry->pc = cpu.pc;
    
  mtrace_buf.head = (mtrace_buf.head + 1) % MTRACE_BUF_SIZE;
  mtrace_buf.count++;
}

void display_mtrace() {
  if (mtrace_buf.count == 0) {
    printf("Memory trace buffer is empty.\n");
    return;
  }
    
  printf("Memory trace (%d entries):\n", mtrace_buf.count);
  printf("%-6s %-10s %-4s %-10s %s\n", 
         "Type", "Address", "Len", "Data", "PC");
  printf("------ ---------- ---- ---------- ----------\n");
    
  int start = mtrace_buf.head - mtrace_buf.count;
  if (start < 0) start += MTRACE_BUF_SIZE;
    
  for (int i = 0; i < mtrace_buf.count; i++) {
    int idx = (start + i) % MTRACE_BUF_SIZE;
    MTraceEntry *entry = &mtrace_buf.entries[idx];
        
    printf("%-6s " FMT_WORD " %4d %10x " FMT_WORD "\n",
           entry->is_write ? "WRITE" : "READ",
           entry->addr,
           entry->len,
           entry->data,
           entry->pc);
  }
}

void clear_mtrace() {
  init_mtrace();
  printf("Memory trace cleared.\n");
}

#endif

uint8_t* guest_to_host(paddr_t paddr) { return pmem + paddr - CONFIG_MBASE; }
paddr_t host_to_guest(uint8_t *haddr) { return haddr - pmem + CONFIG_MBASE; }

static word_t pmem_read(paddr_t addr, int len) {
  word_t ret = host_read(guest_to_host(addr), len);
  return ret;
}

static void pmem_write(paddr_t addr, int len, word_t data) {
  host_write(guest_to_host(addr), len, data);
}

static void out_of_bound(paddr_t addr) {
  panic("address = " FMT_PADDR " is out of bound of pmem [" FMT_PADDR ", " FMT_PADDR "] at pc = " FMT_WORD,
        addr, PMEM_LEFT, PMEM_RIGHT, cpu.pc);
}

void init_mem() {
#if   defined(CONFIG_PMEM_MALLOC)
  pmem = malloc(CONFIG_MSIZE);
  assert(pmem);
#endif
  IFDEF(CONFIG_MEM_RANDOM, memset(pmem, rand(), CONFIG_MSIZE));
  Log("physical memory area [" FMT_PADDR ", " FMT_PADDR "]", PMEM_LEFT, PMEM_RIGHT);
}

word_t paddr_read(paddr_t addr, int len) {
  word_t data = 0;

  if (likely(in_pmem(addr))) {
    data = pmem_read(addr, len);
  } 
#ifdef CONFIG_DEVICE
  else {
    data = mmio_read(addr, len);
  }
#else
  else {
    out_of_bound(addr);
  }
#endif

#ifdef CONFIG_MTRACE
  mtrace_record(addr, data, len, false);
#endif

  return data;
}

void paddr_write(paddr_t addr, int len, word_t data) {
  if (likely(in_pmem(addr))) { 
    pmem_write(addr, len, data);
  }
#ifdef CONFIG_DEVICE
  else {
    mmio_write(addr, len, data);
  }
#else
  else {
    out_of_bound(addr);
  }
#endif

#ifdef CONFIG_MTRACE
  mtrace_record(addr, data, len, true);
#endif
}