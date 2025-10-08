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
#include "watchpoint.h"
#define NR_WP 32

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

bool free_wp(int n){
  WP *curr = head;
  WP *prev = NULL;
  while(curr!=NULL){
    if(curr->NO== n){
      if(prev==NULL){
        head = curr->next;
      }
      else{
        prev->next = curr->next;
      }
      curr->enabled = false;
      curr->triggered = false;
      curr->old_value = 0;
      curr->new_value = 0;
      curr->expr[0] = '\0';
      curr->next = free_;
      free_ = curr;
      // printf("Watchpoint %d deleted\n", NO);
      return 1;
    }
    prev = curr;
    curr = curr->next;
  }
  return 0;
  // printf("No watchpoint %d\n", NO);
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

WP* new_wp(void){
  if(free_==NULL){
    assert(0);
    return NULL;
  }
  WP *new_wp = free_;
  free_ = free_->next;
  new_wp->next = head;
  head = new_wp;
  new_wp->enabled = true;
  new_wp->triggered = false;
  // printf("Watchpoint %d created\n", new_wp->NO);
  return new_wp;
}

bool check_watchpoints(void){
  WP *temp = head;
  bool any_triggered = false;
  int trigger_count = 0;

  while(temp!=NULL){
    if(temp->enabled && !temp->triggered){
      bool success = true;
      word_t new_value = expr(temp->expr, &success);
      if(!success){
        // printf("Failed to evaluate expression for watchpoint %d: %s\n", temp->NO, temp->expr);
        temp = temp->next;
        continue;
      }
      temp->new_value = new_value;
      if(new_value != temp->old_value){
        temp->triggered = true;
        any_triggered = true;
        trigger_count++; 
        printf("Watchpoint %d triggered: %s changed from 0x%08x to 0x%08x\n", temp->NO, temp->expr, temp->old_value, new_value);
        temp->old_value = new_value; // Update old value
      }
    }
    temp = temp->next;
  }

  if (trigger_count > 1) {
    printf("Multiple watchpoints triggered (%d total)\n", trigger_count);
  }
  
  return any_triggered;
}


