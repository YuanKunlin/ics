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
//ics2025\nemu\src\monitor\sdb\watchpoint.c
#include "sdb.h"

#define NR_WP 32

typedef struct watchpoint {
  int NO;
  char expr[128];
  word_t new_value;
  word_t old_value;
  bool enabled;
  bool triggered;
  struct watchpoint *next;

  /* TODO: Add more members if necessary */
}WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

void free_wp(int NO){
  WP *curr = head;
  WP *prev = NULL;
  while(curr!=NULL){
    if(curr->NO==NO){
      if(prev==NULL){
        head = curr->next;
      }
      else{
        prev->next = curr->next;
      }
      curr->next = free_;
      free_ = curr;
      return;
    }
    prev = curr;
    curr = curr->next;
  }
}

void print_watchpoints_info(void){
  WP *temp = head;
  if(temp==NULL){
    printf("No watchpoints\n");
    return;
  }
  printf("Watchpoints:\n");
  printf("===========================\n");
  int total = 0,active = 0,triggered = 0;

  while(temp!=NULL){
    total++;
    if(temp->enabled){
      active++;
      if(temp->triggered) {
        triggered++;
        printf("#%-3d [Triggered] %s = 0x%08x (was: 0x%08x)\n", temp->NO, temp->expr, temp->new_value, temp->old_value);
      }
      else{
        printf("#%-3d [Active]    %s = 0x%08x\n", temp->NO, temp->expr, temp->old_value);
      }
    }
    else{
      printf("#%-3d [Disabled]  %s\n",temp->NO, temp->expr);
    }
    temp = temp->next;
  }
  printf("===========================\n");
  printf("Total: %d, Active: %d, Triggered: %d\n", total, active, triggered);
}
/* TODO: Implement the functionality of watchpoint */

