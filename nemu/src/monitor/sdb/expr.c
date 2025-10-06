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
#include <regex.h>
#include <memory/paddr.h>

enum {
  TK_NOTYPE = 256, TK_EQ,TK_NEQ, TK_AND, TK_OR,
  TK_DEC, TK_HEX, TK_REG,
};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {
  {" +", TK_NOTYPE},
  {"\\+", '+'},
  {"==", TK_EQ},
  {"!=", TK_NEQ},
  {"\\|\\|", TK_OR},
  {"&&", TK_AND},
  {"-", '-'},
  {"\\*", '*'},
  {"/", '/'},
  {"\\(", '('},
  {"\\)", ')'},
  {"0x[0-9a-fA-F]+", TK_HEX},    // 十六进制数
  {"[0-9]+", TK_DEC},            // 十进制数
  {"\\$[a-zA-Z0-9]+", TK_REG},   // 寄存器
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};


static word_t eval(int p, int q, bool *success);
static bool check_parentheses(int p, int q);


void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[1024] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;
  
  nr_token = 0;

  while (e[position] != '\0') {
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        // Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
        //     i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;
        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;
          case TK_DEC:
          case TK_HEX:
          case TK_REG:
            tokens[nr_token].type = rules[i].token_type;
            if(substr_len >= 1024)return false;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            if(nr_token >= 1024)return false;
            break;

          case TK_EQ:
          case TK_NEQ:
          case TK_AND:
          case TK_OR:
            tokens[nr_token].type = rules[i].token_type;
            if(substr_len >= 32) return false;
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            if(nr_token >= 1024) return false;
            break;
          default:
            tokens[nr_token].type = rules[i].token_type;
            nr_token++;
            if(nr_token >= 1024)return false;
            break;
        }
        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }
  return true;
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }
  int result = eval(0,nr_token - 1,success);
  if(*success)return result;
  else return 0;
}

word_t eval(int p,int q,bool *success){
  *success = true;
  if (p > q) {
    *success = false;
    return 0;
  }
  if (tokens[p].type == '-') {
    word_t val = eval(p + 1, q, success);
    if (!*success) return 0;
    return -val;
  }
  else if (tokens[p].type == '*') {
    word_t addr = eval(p + 1, q, success);
    if (!*success) return 0;
    return paddr_read(addr, 4);
  }
  else if (p == q) {
    if (tokens[p].type == TK_DEC) {
      return atoi(tokens[p].str);
    }
    else if (tokens[p].type == TK_HEX) {
      return strtol(tokens[p].str, NULL, 16);
    }
    else if (tokens[p].type == TK_REG) {
      word_t reg_val = isa_reg_str2val(tokens[p].str + 1, success);
      return reg_val;
    }
    else {
      *success = false;
      return 0;
    }
  }
  else if (check_parentheses(p, q) == true) {
    return eval(p + 1, q - 1,success);
  }
  else {
    int op = 0,left = 0;
    for(int i = p;i <= q;i++){
      if(left == 0){
        switch (tokens[i].type){
          case '(':
            left++;
            break;
          case ')':
            *success = false;
            return 0;
          case '+':
            op = i;
          case '-':
            if(i == p || tokens[i-1].type == '(' ||
            tokens[i-1].type == '+' || tokens[i-1].type == '-' ||
            tokens[i-1].type == '*' || tokens[i-1].type == '/' ||
            tokens[i-1].type == TK_EQ || tokens[i-1].type == TK_NEQ ||
            tokens[i-1].type == TK_AND || tokens[i-1].type == TK_OR)continue;
            op = i;
            break;
          case '*':
            if(i == p || tokens[i-1].type == '(' ||
            tokens[i-1].type == '+' || tokens[i-1].type == '-' ||
            tokens[i-1].type == '*' || tokens[i-1].type == '/' ||
            tokens[i-1].type == TK_EQ || tokens[i-1].type == TK_NEQ ||
            tokens[i-1].type == TK_AND || tokens[i-1].type == TK_OR)continue; 
            op = (tokens[op].type == '+' || tokens[op].type == '-')?op:i;
            break;
          case '/':
            op = (tokens[op].type == '+' || tokens[op].type == '-')?op:i;
            break;
          default:
            break;
        }
      }
      else{
        if(tokens[i].type == '('){
          left++;
        }
        else if(tokens[i].type == ')'){
          left--;
        }
      }
    }
    word_t val1 = eval(p, op - 1,success);
    if(!*success)return 0;
    word_t val2 = eval(op + 1, q,success);
    if(!*success)return 0;
    switch (tokens[op].type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': 
        if(val2 != 0)return val1 / val2;
        else {*success = false;return 0;}
      case TK_EQ: return val1 == val2;
      case TK_NEQ: return val1 != val2;
      case TK_AND: return val1 && val2;
      case TK_OR: return val1 || val2;
      default: assert(0);
    }
  }
}

bool check_parentheses(int p, int q) {
  if (tokens[p].type != '(' || tokens[q].type != ')'|| p > q) {
    return false;
  }
  int i = 0;
  p++;
  q--;
  while(p <= q){
    if(tokens[p].type == '(')i--;
    else if(tokens[p].type == ')')i++;
    if(i > 0)return false;
    p++;
  }
  if(i == 0)return true;
  return false;
}