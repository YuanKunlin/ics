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

#include <isa.h>
#include <memory/host.h>
#include <memory/vaddr.h>
#include <device/map.h>

#define IO_SPACE_MAX (32 * 1024 * 1024)

static uint8_t *io_space = NULL;
static uint8_t *p_space = NULL;

#ifdef CONFIG_DTRACE
extern bool dtrace_enabled;
extern char dtrace_filter[64];

static inline bool dtrace_filter_match(const char *dev_name) {
  if (dtrace_filter[0] == '\0') return true;
  return strstr(dev_name, dtrace_filter) != NULL;
}
#endif


static inline void check_dtrace(paddr_t addr, int len, bool is_write, word_t data, IOMap *map) {
#ifdef CONFIG_DTRACE
    if (dtrace_enabled && map && dtrace_filter_match(map->name)) {
      printf("[DTRACE] Found device: %s\n", map->name);
      uint32_t offset = addr - map->low;
      const char *type = is_write ? "WRITE" : "READ";
      const char *size_str = (len == 1) ? "byte" : (len == 2) ? "word" : "dword";
    
    printf("[DTRACE] %s %s+0x%x (%s): 0x%x", 
           type, map->name, offset, size_str, data);
    
    if (strcmp(map->name, "serial") == 0 && len == 1 && data >= 32 && data < 127) {
      printf(" ('%c')", (char)data);
    }
    printf("\n");
  }
#endif
}

uint8_t* new_space(int size) {
  uint8_t *p = p_space;
  // page aligned;
  size = (size + (PAGE_SIZE - 1)) & ~PAGE_MASK;
  p_space += size;
  assert(p_space - io_space < IO_SPACE_MAX);
  return p;
}

static void check_bound(IOMap *map, paddr_t addr) {
  if (map == NULL) {
    Assert(map != NULL, "address (" FMT_PADDR ") is out of bound at pc = " FMT_WORD, addr, cpu.pc);
  } else {
    Assert(addr <= map->high && addr >= map->low,
        "address (" FMT_PADDR ") is out of bound {%s} [" FMT_PADDR ", " FMT_PADDR "] at pc = " FMT_WORD,
        addr, map->name, map->low, map->high, cpu.pc);
  }
}

static void invoke_callback(io_callback_t c, paddr_t offset, int len, bool is_write) {
  if (c != NULL) { c(offset, len, is_write); }
}

void init_map() {
  io_space = malloc(IO_SPACE_MAX);
  assert(io_space);
  p_space = io_space;
}

word_t map_read(paddr_t addr, int len, IOMap *map) {
  assert(len >= 1 && len <= 8);
  check_bound(map, addr);
  paddr_t offset = addr - map->low;
  invoke_callback(map->callback, offset, len, false); // prepare data to read
  word_t ret = host_read(map->space + offset, len);
  check_dtrace(addr, len, false, ret,map);
  return ret;
}

void map_write(paddr_t addr, int len, word_t data, IOMap *map) {
  assert(len >= 1 && len <= 8);
  check_bound(map, addr);
  paddr_t offset = addr - map->low;
  host_write(map->space + offset, len, data);
  check_dtrace(addr, len, true, data,map);
  invoke_callback(map->callback, offset, len, true);
}
