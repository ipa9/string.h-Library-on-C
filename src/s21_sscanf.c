#include <limits.h>
#include <stdint.h>

#include "s21_string.h"

static int s21_isspace(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
         c == '\v';
}

static int s21_isdigit_s(char c) { return c >= '0' && c <= '9'; }

static int s21_isxdigit(char c) {
  return s21_isdigit_s(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static int s21_hexval(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

typedef struct {
  int suppress;
  int width;
  int has_width;
  char length;
  char specifier;
} ScanSpec;

static const char* scan_parse_spec(const char* fmt, ScanSpec* sp) {
  sp->suppress = 0;
  sp->width = 0;
  sp->has_width = 0;
  sp->length = 0;
  sp->specifier = 0;

  if (*fmt == '*') {
    sp->suppress = 1;
    fmt++;
  }
  while (s21_isdigit_s(*fmt)) {
    sp->width = sp->width * 10 + (*fmt - '0');
    sp->has_width = 1;
    fmt++;
  }
  if (*fmt == 'h' || *fmt == 'l' || *fmt == 'L') {
    sp->length = *fmt;
    fmt++;
  }
  sp->specifier = *fmt;
  if (*fmt) fmt++;
  return fmt;
}

static int scan_int(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int consumed = 0;
  int max_w = sp->has_width ? sp->width : INT_MAX;

  while (s21_isspace(*s)) s++;

  int sign = 1;
  if (consumed < max_w && (*s == '+' || *s == '-')) {
    if (*s == '-') sign = -1;
    s++;
    consumed++;
  }

  int base = 10;
  if (sp->specifier == 'i') {
    if (consumed < max_w && *s == '0') {
      s++;
      consumed++;
      if (consumed < max_w && (*s == 'x' || *s == 'X')) {
        base = 16;
        s++;
        consumed++;
      } else {
        base = 8;
      }
    }
  } else if (sp->specifier == 'o') {
    base = 8;
  } else if (sp->specifier == 'x' || sp->specifier == 'X') {
    base = 16;
    if (consumed < max_w && *s == '0') {
      s++;
      consumed++;
      if (consumed < max_w && (*s == 'x' || *s == 'X')) {
        s++;
        consumed++;
      }
    }
  }

  int has_digits = 0;
  long long val = 0;
  while (consumed < max_w && *s != '\0') {
    int digit = -1;
    if (base <= 10 && *s >= '0' && *s < '0' + base) {
      digit = *s - '0';
    } else if (base == 16) {
      digit = s21_hexval(*s);
    }
    if (digit < 0 || digit >= base) break;
    val = val * base + digit;
    s++;
    consumed++;
    has_digits = 1;
  }

  if (!has_digits) return 0;

  val *= sign;

  if (!sp->suppress) {
    if (sp->length == 'h') {
      short* p = va_arg(*ap, short*);
      *p = (short)val;
    } else if (sp->length == 'l') {
      long* p = va_arg(*ap, long*);
      *p = (long)val;
    } else {
      int* p = va_arg(*ap, int*);
      *p = (int)val;
    }
  }

  *src = s;
  return sp->suppress ? 0 : 1;
}

static int scan_uint(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int consumed = 0;
  int max_w = sp->has_width ? sp->width : INT_MAX;

  while (s21_isspace(*s)) s++;

  int base = 10;
  if (sp->specifier == 'o') {
    base = 8;
  } else if (sp->specifier == 'x' || sp->specifier == 'X') {
    base = 16;
    if (consumed < max_w && *s == '0') {
      s++;
      consumed++;
      if (consumed < max_w && (*s == 'x' || *s == 'X')) {
        s++;
        consumed++;
      }
    }
  }

  int has_digits = 0;
  unsigned long long val = 0;
  while (consumed < max_w && *s != '\0') {
    int digit = -1;
    if (base <= 10 && *s >= '0' && *s < '0' + base) {
      digit = *s - '0';
    } else if (base == 16) {
      digit = s21_hexval(*s);
    }
    if (digit < 0 || digit >= base) break;
    val = val * base + digit;
    s++;
    consumed++;
    has_digits = 1;
  }

  if (!has_digits) return 0;

  if (!sp->suppress) {
    if (sp->length == 'h') {
      unsigned short* p = va_arg(*ap, unsigned short*);
      *p = (unsigned short)val;
    } else if (sp->length == 'l') {
      unsigned long* p = va_arg(*ap, unsigned long*);
      *p = (unsigned long)val;
    } else {
      unsigned int* p = va_arg(*ap, unsigned int*);
      *p = (unsigned int)val;
    }
  }

  *src = s;
  return sp->suppress ? 0 : 1;
}

static int scan_float(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int consumed = 0;
  int max_w = sp->has_width ? sp->width : INT_MAX;

  while (s21_isspace(*s)) s++;

  int sign = 1;
  if (consumed < max_w && (*s == '+' || *s == '-')) {
    if (*s == '-') sign = -1;
    s++;
    consumed++;
  }

  long double val = 0.0L;
  int has_digits = 0;
  while (consumed < max_w && s21_isdigit_s(*s)) {
    val = val * 10.0L + (*s - '0');
    s++;
    consumed++;
    has_digits = 1;
  }

  if (consumed < max_w && *s == '.') {
    s++;
    consumed++;
    long double frac = 0.1L;
    while (consumed < max_w && s21_isdigit_s(*s)) {
      val += (*s - '0') * frac;
      frac /= 10.0L;
      s++;
      consumed++;
      has_digits = 1;
    }
  }

  if (!has_digits) return 0;

  if (consumed < max_w && (*s == 'e' || *s == 'E')) {
    s++;
    consumed++;
    int exp_sign = 1;
    if (consumed < max_w && (*s == '+' || *s == '-')) {
      if (*s == '-') exp_sign = -1;
      s++;
      consumed++;
    }
    int exp_val = 0;
    while (consumed < max_w && s21_isdigit_s(*s)) {
      exp_val = exp_val * 10 + (*s - '0');
      s++;
      consumed++;
    }
    long double mult = 1.0L;
    for (int i = 0; i < exp_val; i++) {
      mult *= 10.0L;
    }
    if (exp_sign > 0)
      val *= mult;
    else
      val /= mult;
  }

  val *= sign;

  if (!sp->suppress) {
    if (sp->length == 'L') {
      long double* p = va_arg(*ap, long double*);
      *p = val;
    } else if (sp->length == 'l') {
      double* p = va_arg(*ap, double*);
      *p = (double)val;
    } else {
      float* p = va_arg(*ap, float*);
      *p = (float)val;
    }
  }

  *src = s;
  return sp->suppress ? 0 : 1;
}

static int scan_string(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int consumed = 0;
  int max_w = sp->has_width ? sp->width : INT_MAX;

  while (s21_isspace(*s)) s++;

  if (*s == '\0') return 0;

  char* dest = S21_NULL;
  if (!sp->suppress) {
    dest = va_arg(*ap, char*);
  }

  int count = 0;
  while (consumed < max_w && *s != '\0' && !s21_isspace(*s)) {
    if (dest) dest[count] = *s;
    count++;
    s++;
    consumed++;
  }
  if (dest) dest[count] = '\0';

  *src = s;
  return (count > 0 && !sp->suppress) ? 1 : 0;
}

static int scan_char(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int max_w = sp->has_width ? sp->width : 1;

  if (*s == '\0') return 0;

  char* dest = S21_NULL;
  if (!sp->suppress) {
    dest = va_arg(*ap, char*);
  }

  for (int i = 0; i < max_w && *s != '\0'; i++) {
    if (dest) dest[i] = *s;
    s++;
  }

  *src = s;
  return sp->suppress ? 0 : 1;
}

static int scan_pointer(const char** src, ScanSpec* sp, va_list* ap) {
  const char* s = *src;
  int consumed = 0;
  int max_w = sp->has_width ? sp->width : INT_MAX;

  while (s21_isspace(*s)) s++;

  if (consumed + 1 < max_w && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
    s += 2;
    consumed += 2;
  }

  unsigned long long val = 0;
  int has_digits = 0;
  while (consumed < max_w && s21_isxdigit(*s)) {
    val = val * 16 + s21_hexval(*s);
    s++;
    consumed++;
    has_digits = 1;
  }

  if (!has_digits) return 0;

  if (!sp->suppress) {
    void** p = va_arg(*ap, void**);
    *p = (void*)(uintptr_t)val;
  }

  *src = s;
  return sp->suppress ? 0 : 1;
}

int s21_sscanf(const char* str, const char* format, ...) {
  va_list ap;
  va_start(ap, format);

  int count = 0;
  const char* s = str;
  int error = 0;

  while (*format && !error) {
    if (s21_isspace(*format)) {
      while (s21_isspace(*s)) s++;
      format++;
      continue;
    }

    if (*format != '%') {
      if (*s == *format) {
        s++;
        format++;
      } else {
        error = 1;
      }
      continue;
    }

    format++;

    if (*format == '%') {
      while (s21_isspace(*s)) s++;
      if (*s == '%') {
        s++;
        format++;
      } else {
        error = 1;
      }
      continue;
    }

    ScanSpec sp;
    format = scan_parse_spec(format, &sp);

    int matched = 0;
    switch (sp.specifier) {
      case 'c':
        matched = scan_char(&s, &sp, &ap);
        break;
      case 'd':
      case 'i':
        matched = scan_int(&s, &sp, &ap);
        break;
      case 'u':
        matched = scan_uint(&s, &sp, &ap);
        break;
      case 'o':
        sp.specifier = 'o';
        matched = scan_uint(&s, &sp, &ap);
        break;
      case 'x':
      case 'X':
        matched = scan_uint(&s, &sp, &ap);
        break;
      case 'e':
      case 'E':
      case 'f':
      case 'g':
      case 'G':
        matched = scan_float(&s, &sp, &ap);
        break;
      case 's':
        matched = scan_string(&s, &sp, &ap);
        break;
      case 'p':
        matched = scan_pointer(&s, &sp, &ap);
        break;
      case 'n':
        if (!sp.suppress) {
          int* np = va_arg(ap, int*);
          *np = (int)(s - str);
        }
        break;
      default:
        error = 1;
        break;
    }

    if (sp.specifier != 'n') {
      if (matched > 0) {
        count += matched;
      } else if (!sp.suppress && sp.specifier != 'n') {
        error = 1;
      }
    }
  }

  va_end(ap);

  if (count == 0 && error && *str == '\0') return -1;

  return count;
}
