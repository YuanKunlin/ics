#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "sdb.h"
#include <common.h>
#define NR_WP 32

typedef struct watchpoint {
  int NO;
  char expr[128];
  word_t new_value;
  word_t old_value;
  bool enabled;
  bool triggered;
  struct watchpoint *next;
} WP;

// 函数声明
void init_wp_pool(void);
WP* new_wp(void);
bool free_wp(int NO);
bool check_watchpoints(void);
void print_watchpoints_info(void);

#endif