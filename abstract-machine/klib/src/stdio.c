#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static int number_to_string(char *out, unsigned long value, int base, int width, char pad) {
  char buffer[32];
  char *p = buffer + sizeof(buffer) - 1;
  *p = '\0';
  
  const char *digits = "0123456789abcdef";
  int len = 0;

  do {
    *--p = digits[value % base];
    value /= base;
    len++;
  } while (value > 0);

  while (len < width) {
    *--p = pad;
    len++;
  }

  char *src = p;
  while (*src) {
    *out++ = *src++;
  }
  return len;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  char *start = out;
  
  while (*fmt) {
    if (*fmt != '%') {
      *out++ = *fmt++;
      continue;
    }
    
    const char *format_start = fmt;  // 记录格式开始位置
    fmt++;
    
    // 解析格式标志和宽度
    int width = 0;
    char pad = ' ';
    
    // 解析标志字符
    if (*fmt == '0') {
      pad = '0';
      fmt++;
    }
    
    // 解析宽度
    while (*fmt >= '0' && *fmt <= '9') {
      width = width * 10 + (*fmt - '0');
      fmt++;
    }
    
    // 处理格式说明符
    switch (*fmt) {
      case 'd': {
        int value = va_arg(ap, int);
        if (value < 0) {
          *out++ = '-';
          value = -value;
        }
        out += number_to_string(out, value, 10, width, pad);
        break;
      }
      case 'u': {
        unsigned int value = va_arg(ap, unsigned int);
        out += number_to_string(out, value, 10, width, pad);
        break;
      }
      case 'x': {
        unsigned int value = va_arg(ap, unsigned int);
        out += number_to_string(out, value, 16, width, pad);
        break;
      }
      case 'p': {
        uintptr_t value = (uintptr_t)va_arg(ap, void*);
        *out++ = '0';
        *out++ = 'x';
        out += number_to_string(out, value, 16, width, pad);
        break;
      }
      case 's': {
        char *str = va_arg(ap, char*);
        while (*str) {
          *out++ = *str++;
        }
        break;
      }
      case 'c': {
        char c = (char)va_arg(ap, int);
        *out++ = c;
        break;
      }
      case '%': {
        *out++ = '%';
        break;
      }
      default:
        *out++ = '%';
        while (format_start < fmt) {
          *out++ = *format_start++;
        }
        break;
    }
    fmt++;
  }
  
  *out = '\0';
  return out - start;
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int result = vsprintf(out, fmt, ap);
  va_end(ap);
  return result;
}

int printf(const char *fmt, ...) {
  // 添加边界检查
  if (fmt == NULL) {
    char msg[] = "(null format)";
    for (int i = 0; msg[i]; i++) putch(msg[i]);
    return 0;
  }
  
  char buffer[8172];
  va_list ap;
  va_start(ap, fmt);
  
  // 使用安全的vsnprintf
  int len = vsnprintf(buffer, sizeof(buffer), fmt, ap);
  if (len < 0 || len >= sizeof(buffer)) {
    len = sizeof(buffer) - 1;
    buffer[len] = '\0';
  }
  va_end(ap);
  
  for (int i = 0; i < len; i++) {
    putch(buffer[i]);
  }
  
  return len;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int result = vsnprintf(out, n, fmt, ap);
  va_end(ap);
  return result;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  if (n == 0 || out == NULL) return 0;
  
  char *start = out;
  char *end = out + n - 1;
  
  while (*fmt && out < end) {
    if (*fmt != '%') {
      *out++ = *fmt++;
      continue;
    }
    
    const char *format_start = fmt++;
    int width = 0;
    char pad = ' ';
    
    // 解析格式
    if (*fmt == '0') { pad = '0'; fmt++; }
    while (*fmt >= '0' && *fmt <= '9') {
      width = width * 10 + (*fmt - '0');
      fmt++;
    }
    
    switch (*fmt) {
      case 'd': {
        if (out + 32 > end) goto done;  // 更保守的空间检查
        int value = va_arg(ap, int);
        if (value < 0) {
          if (out < end) *out++ = '-';
          value = -value;
        }
        out += number_to_string(out, value, 10, width, pad);
        break;
      }
      case 'u': {
        if (out + 32 > end) goto done;
        unsigned int value = va_arg(ap, unsigned int);
        out += number_to_string(out, value, 10, width, pad);
        break;
      }
      case 'x': {
        if (out + 32 > end) goto done;
        unsigned int value = va_arg(ap, unsigned int);
        out += number_to_string(out, value, 16, width, pad);
        break;
      }
      case 'p': {
        if (out + 34 > end) goto done;  // 指针格式需要更多空间
        uintptr_t value = (uintptr_t)va_arg(ap, void*);
        if (out < end) *out++ = '0';
        if (out < end) *out++ = 'x';
        out += number_to_string(out, value, 16, width, pad);
        break;
      }
      case 's': {
        char *str = va_arg(ap, char*);
        if (str == NULL) str = "(null)";
        while (*str && out < end) {
          *out++ = *str++;
        }
        break;
      }
      case 'c': {
        if (out < end) {
          char c = (char)va_arg(ap, int);
          *out++ = c;
        }
        break;
      }
      case '%': {
        if (out < end) *out++ = '%';
        break;
      }
      default:
        if (out < end) *out++ = '%';
        while (format_start < fmt && out < end) {
          *out++ = *format_start++;
        }
        break;
    }
    fmt++;
  }
  
done:
  *out = '\0';
  return out - start;
}
#endif
