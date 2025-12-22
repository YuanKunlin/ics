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
// src/monitor/sdb/sdb.c
#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include "memory/vaddr.h"
#include "memory/paddr.h"
#include "watchpoint.h"
#include "sdb.h"
#include <etrace.h>

static int is_batch_mode = false;

void init_regex();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}
static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}
static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}
static int cmd_help(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);
#ifdef CONFIG_ITRACE
static int cmd_iringbuf(char *args);
#endif
#ifdef CONFIG_MTRACE
static int cmd_mtrace(char *args);
#endif
#ifdef CONFIG_FTRACE
static int cmd_ftrace(char *args);
#endif
#ifdef CONFIG_DTRACE
bool dtrace_enabled = true;
char dtrace_filter[64] = "";
static int cmd_dtrace(char *args);
#endif
#ifdef CONFIG_ETRACE
int enable_etrace = 0;
static int cmd_etrace(char *args);
void etrace_dump();
#endif
static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },
  { "si", "Step into instruction", cmd_si },
  { "info", "Print register status or watchpoint information", cmd_info },
  { "x", "Scan memory", cmd_x },
  { "p", "Evaluate expression", cmd_p },
  { "w", "Set a watchpoint", cmd_w },
  { "d", "Delete a watchpoint", cmd_d },
#ifdef CONFIG_ITRACE
  { "iringbuf", "Display instruction ring buffer", cmd_iringbuf },
#endif
#ifdef CONFIG_MTRACE
  { "mtrace", "Display memory access trace", cmd_mtrace },
#endif
#ifdef CONFIG_FTRACE
  { "ftrace", "Display function call trace", cmd_ftrace },
#endif
#ifdef CONFIG_DTRACE
  { "dtrace", "Control device tracing", cmd_dtrace },
#endif
#ifdef CONFIG_ETRACE
  { "etrace", "Control exception trace", cmd_etrace },
#endif
};

#define NR_CMD ARRLEN(cmd_table)


static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf(ANSI_FG_YELLOW"%-4s"ANSI_NONE" - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args){
  if(args==NULL){
    cpu_exec(1);
    return 0;
  }
  char *arg = strtok(NULL, " ");
  if(arg==NULL){
    cpu_exec(1);
    return 0;
  }
  int n = atoi(arg);
  if(n<=0){
    printf("Invalid argument\n");
    return 0;
  }
  cpu_exec(n);
  return 0;
}

static int cmd_info(char *args){
  if(args==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  char *arg = strtok(NULL, " ");
  if(arg==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  if(strcmp(arg,"r")==0){
    isa_reg_display();
    return 0;
  }
  else if(strcmp(arg,"w")==0){
    print_watchpoints_info();
    return 0;
  }
  else{
    printf("Invalid argument\n");
    return 0;
  }
}

static int cmd_x(char *args){
  if(args==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  char *arg1 = strtok(NULL, " ");
  if(arg1==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  int n = atoi(arg1);
  if(n<=0){
    printf("Invalid argument\n");
    return 0;
  }
  char *arg2 = arg1 + strlen(arg1) + 1;
  if(arg2==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  bool success = true;
  word_t addr = expr(arg2, &success);
  if(!success){
    printf("Invalid expression\n");
    return 0;
  }
  for(int i=0;i<n;i++){
    if(i%4==0) printf("0x%08x: ",addr+i*4);
    printf("0x%08x ",vaddr_read(addr+i*4,4));
    if(i%4==3) printf("\n");
  }
  if(n%4!=0) printf("\n");
  return 0;
}

static int cmd_p(char *args){
  if(args==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  bool success = true;
  word_t result = expr(args, &success);
  if(!success){
    printf("Invalid expression\n");
    return 0;
  }
  printf("%u\n",result);
  return 0;
}

static int cmd_w(char *args){
  if(args==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  bool success = true;
  word_t result = expr(args, &success);
  if(!success){
    printf("Invalid expression\n");
    return 0;
  }
  WP *wp = new_wp();
  if(wp==NULL){
    printf("No free watchpoint\n");
    return 0;
  }
  wp->new_value = result;
  strcpy(wp->expr, args);
  printf("Watchpoint %d: %s\n", wp->NO, wp->expr);
  return 0;
}

static int cmd_d(char *args){
  if(args==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  char *arg = strtok(NULL, " ");
  if(arg==NULL){
    printf("Invalid argument\n");
    return 0;
  }
  int n = atoi(arg);
  if(n<0){
    printf("Invalid argument\n");
    return 0;
  }
  if(!free_wp(n)){
    printf("No watchpoint %d\n", n);
    return 0;
  }
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}

#ifdef CONFIG_ITRACE
static int cmd_iringbuf(char *args){
  if (args == NULL) {
    display_iringbuf();
    return 0;
  }
  if (strcmp(args, "on") == 0) {
    enable_iringbuf(true);
  } else if (strcmp(args, "off") == 0) {
    enable_iringbuf(false);
  } else if (strcmp(args, "clear") == 0) {
    clear_iringbuf();
  } else if (strcmp(args, "status") == 0) {
    printf("Instruction ring buffer is %s.\n", 
      get_iringbuf_status() ? "enabled" : "disabled");
  } else {
    printf("Usage: iringbuf [on|off|clear|status]\n");
  }
    
  return 0;
}
#endif

#ifdef CONFIG_MTRACE
static int cmd_mtrace(char *args) {
  if (args == NULL) {
    display_mtrace();
  } else if (strcmp(args, "clear") == 0) {
    clear_mtrace();
  } else {
    printf("Usage: mtrace [clear]\n");
  }
  return 0;
}
#endif

#ifdef CONFIG_FTRACE
static int cmd_ftrace(char *args) {
    if (args == NULL) {
        display_ftrace();
    } else if (strcmp(args, "on") == 0) {
        enable_ftrace(true);
    } else if (strcmp(args, "off") == 0) {
        enable_ftrace(false);
    } else {
        printf("Usage: ftrace [on|off]\n");
    }
    return 0;
}
#endif

#ifdef CONFIG_DTRACE
static int cmd_dtrace(char *args) {
  if (args == NULL) {
    printf("Device trace is %s\n", dtrace_enabled ? "enabled" : "disabled");
    if (dtrace_filter[0] != '\0') {
      printf("Device trace filter: '%s'\n", dtrace_filter);
    } else {
      printf("Device trace filter: all devices\n");
    }
    return 0;
  }
  
  if (strcmp(args, "on") == 0) {
    dtrace_enabled = true;
    printf("Device trace enabled\n");
  } else if (strcmp(args, "off") == 0) {
    dtrace_enabled = false;
    printf("Device trace disabled\n");
  } else if (strcmp(args, "clear") == 0) {
    dtrace_filter[0] = '\0';
    printf("Device trace filter cleared\n");
  } else if (strcmp(args, "devices") == 0 || strcmp(args, "list") == 0) {
    printf("Available devices for filtering:\n");
    printf("  serial    - Serial port (character output)\n");
    printf("  rtc       - Real-time clock (timer)\n");
    printf("  vgactl    - VGA controller\n");
    printf("  vmem      - Video memory\n");
    printf("  keyboard  - Keyboard input\n");
    printf("  audio     - Audio device\n");
  } else {
    // 设置设备过滤器
    strncpy(dtrace_filter, args, sizeof(dtrace_filter) - 1);
    dtrace_filter[sizeof(dtrace_filter) - 1] = '\0';
    printf("Device trace filter set to: '%s'\n", dtrace_filter);
  }
  return 0;
}
#endif

#ifdef CONFIG_ETRACE
static int cmd_etrace(char *args) {
  if (args == NULL || strcmp(args, "on") == 0) {
    enable_etrace = 1;
    printf("etrace enabled\n");
  } else if (strcmp(args, "off") == 0) {
    enable_etrace = 0;
    printf("etrace disabled\n");
  } else if (strcmp(args, "dump") == 0) {
    etrace_dump();
  } else if (strcmp(args, "clear") == 0) {
    etrace_clear();
  } else {
    printf("Usage: etrace [on|off|dump|clear]\n");
  }
  return 0;
}

void etrace_dump() {
  printf("=== Exception Trace (latest %d entries) ===\n", etrace_buf.count);
  printf("%-8s %-10s %-8s %-8s %-12s %s\n", 
       "Index", "Cycle", "PC", "Cause", "EPC", "Type");
  
  for (int i = 0; i < etrace_buf.count; i++) {
    int idx = (etrace_buf.head + i) % ETRACE_BUFFER_SIZE;
    ETraceEntry *e = &etrace_buf.buffer[idx];
        
    const char *type_str = e->type == 0 ? "ENTER" : "EXIT";
    const char *cause_str = "UNKNOWN";
        
    // 转换异常原因
    switch (e->cause) {
      case 0: cause_str = "INSTR_ADDR_MISALIGNED"; break;
      case 1: cause_str = "INSTR_ACCESS_FAULT"; break;
      case 2: cause_str = "ILLEGAL_INSTR"; break;
      case 3: cause_str = "BREAKPOINT"; break;
      case 4: cause_str = "LOAD_ADDR_MISALIGNED"; break;
      case 5: cause_str = "LOAD_ACCESS_FAULT"; break;
      case 6: cause_str = "STORE_ADDR_MISALIGNED"; break;
      case 7: cause_str = "STORE_ACCESS_FAULT"; break;
      case 8: cause_str = "ECALL_U"; break;
      case 11: cause_str = "ECALL_M"; break;  // 你的yield()触发这个
      // ... 其他异常
      default: break;
    }
        
    printf("%-8d %-10lu 0x%06x %-8d 0x%06x %s (%s)\n",
         i, e->cycle, e->pc, e->cause, e->epc, type_str, cause_str);
  }
}
#endif