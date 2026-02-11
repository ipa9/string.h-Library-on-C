#include <limits.h>
#include <math.h>
#include <stdint.h>

#include "s21_string.h"

/* ======== Вспомогательные структуры и функции ======== */

typedef struct {
  int minus;
  int plus;
  int space;
  int hash;
  int zero;
  int width;
  int precision;
  int has_precision;
  char length;    /* 'h', 'l', 'L' */
  char specifier; /* c, d, i, f, s, u, %, e, E, g, G, o, x, X, p, n */
} FormatSpec;

static int s21_isdigit(char c) { return c >= '0' && c <= '9'; }

/* Переворот строки на месте */
static void s21_reverse(char* str, int len) {
  int i = 0, j = len - 1;
  while (i < j) {
    char tmp = str[i];
    str[i] = str[j];
    str[j] = tmp;
    i++;
    j--;
  }
}

/* Число -> строка (unsigned) */
static int s21_utoa_base(unsigned long long val, char* buf, int base,
                         int upper) {
  const char* digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  int i = 0;
  if (val == 0) {
    buf[i++] = '0';
  } else {
    while (val > 0) {
      buf[i++] = digits[val % base];
      val /= base;
    }
  }
  buf[i] = '\0';
  s21_reverse(buf, i);
  return i;
}

/* Запись символа в буфер */
static void s21_buf_putchar(char* str, int* pos, char c) {
  str[*pos] = c;
  (*pos)++;
}

/* Заполнение символом */
static void s21_buf_fill(char* str, int* pos, char c, int count) {
  for (int i = 0; i < count; i++) {
    s21_buf_putchar(str, pos, c);
  }
}

/* Запись строки в буфер */
static void s21_buf_putstr(char* str, int* pos, const char* s, int len) {
  for (int i = 0; i < len; i++) {
    s21_buf_putchar(str, pos, s[i]);
  }
}

/* ======== Парсинг формата ======== */

static const char* parse_flags(const char* fmt, FormatSpec* spec) {
  int done = 0;
  while (!done) {
    switch (*fmt) {
      case '-':
        spec->minus = 1;
        fmt++;
        break;
      case '+':
        spec->plus = 1;
        fmt++;
        break;
      case ' ':
        spec->space = 1;
        fmt++;
        break;
      case '#':
        spec->hash = 1;
        fmt++;
        break;
      case '0':
        spec->zero = 1;
        fmt++;
        break;
      default:
        done = 1;
        break;
    }
  }
  return fmt;
}

static const char* parse_width(const char* fmt, FormatSpec* spec, va_list* ap) {
  if (*fmt == '*') {
    spec->width = va_arg(*ap, int);
    if (spec->width < 0) {
      spec->minus = 1;
      spec->width = -spec->width;
    }
    fmt++;
  } else {
    while (s21_isdigit(*fmt)) {
      spec->width = spec->width * 10 + (*fmt - '0');
      fmt++;
    }
  }
  return fmt;
}

static const char* parse_precision(const char* fmt, FormatSpec* spec,
                                   va_list* ap) {
  if (*fmt == '.') {
    spec->has_precision = 1;
    spec->precision = 0;
    fmt++;
    if (*fmt == '*') {
      spec->precision = va_arg(*ap, int);
      if (spec->precision < 0) {
        spec->has_precision = 0;
        spec->precision = 0;
      }
      fmt++;
    } else {
      while (s21_isdigit(*fmt)) {
        spec->precision = spec->precision * 10 + (*fmt - '0');
        fmt++;
      }
    }
  }
  return fmt;
}

static const char* parse_length(const char* fmt, FormatSpec* spec) {
  if (*fmt == 'h' || *fmt == 'l' || *fmt == 'L') {
    spec->length = *fmt;
    fmt++;
  }
  return fmt;
}

/* ======== Обработка спецификаторов ======== */

static void handle_char(char* str, int* pos, FormatSpec* spec, va_list* ap) {
  char c;
  if (spec->length == 'l') {
    c = (char)va_arg(*ap, int); /* wint_t -> char для простоты */
  } else {
    c = (char)va_arg(*ap, int);
  }
  int padding = spec->width > 1 ? spec->width - 1 : 0;
  if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
  s21_buf_putchar(str, pos, c);
  if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
}

static void handle_string(char* str, int* pos, FormatSpec* spec, va_list* ap) {
  const char* s = va_arg(*ap, const char*);
  if (s == S21_NULL) s = "(null)";
  int slen = (int)s21_strlen(s);
  if (spec->has_precision && spec->precision < slen) slen = spec->precision;
  int padding = spec->width > slen ? spec->width - slen : 0;
  if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
  s21_buf_putstr(str, pos, s, slen);
  if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
}

static void handle_int(char* str, int* pos, FormatSpec* spec, va_list* ap) {
  long long val;
  if (spec->length == 'l') {
    val = va_arg(*ap, long);
  } else if (spec->length == 'h') {
    val = (short)va_arg(*ap, int);
  } else {
    val = va_arg(*ap, int);
  }

  int negative = 0;
  unsigned long long uval;
  if (val < 0) {
    negative = 1;
    uval = (unsigned long long)(-val);
  } else {
    uval = (unsigned long long)val;
  }

  char num_buf[64];
  int num_len = s21_utoa_base(uval, num_buf, 10, 0);

  /* Точность 0 + значение 0: ничего не печатаем */
  if (spec->has_precision && spec->precision == 0 && uval == 0) {
    num_len = 0;
    num_buf[0] = '\0';
  }

  /* Точность: минимальное кол-во цифр */
  int prec = spec->has_precision ? spec->precision : 1;
  int zero_pad = prec > num_len ? prec - num_len : 0;

  /* Знаковый символ */
  char sign = 0;
  if (negative)
    sign = '-';
  else if (spec->plus)
    sign = '+';
  else if (spec->space)
    sign = ' ';

  int content_len = num_len + zero_pad + (sign ? 1 : 0);
  int padding = spec->width > content_len ? spec->width - content_len : 0;

  /* Если zero-fill и нет точности, заполняем нулями */
  char fill_char = ' ';
  if (spec->zero && !spec->minus && !spec->has_precision) {
    fill_char = '0';
  }

  if (fill_char == '0') {
    if (sign) s21_buf_putchar(str, pos, sign);
    s21_buf_fill(str, pos, '0', padding);
    s21_buf_fill(str, pos, '0', zero_pad);
    s21_buf_putstr(str, pos, num_buf, num_len);
  } else {
    if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
    if (sign) s21_buf_putchar(str, pos, sign);
    s21_buf_fill(str, pos, '0', zero_pad);
    s21_buf_putstr(str, pos, num_buf, num_len);
    if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
  }
}

static void handle_unsigned(char* str, int* pos, FormatSpec* spec, va_list* ap,
                            int base, int upper) {
  unsigned long long val;
  if (spec->length == 'l') {
    val = va_arg(*ap, unsigned long);
  } else if (spec->length == 'h') {
    val = (unsigned short)va_arg(*ap, unsigned int);
  } else {
    val = va_arg(*ap, unsigned int);
  }

  char num_buf[64];
  int num_len = s21_utoa_base(val, num_buf, base, upper);

  /* Точность 0 + значение 0: ничего не печатаем */
  if (spec->has_precision && spec->precision == 0 && val == 0) {
    num_len = 0;
    num_buf[0] = '\0';
  }

  int prec = spec->has_precision ? spec->precision : 1;
  int zero_pad = prec > num_len ? prec - num_len : 0;

  /* Префикс для # */
  const char* prefix = "";
  int prefix_len = 0;
  if (spec->hash && val != 0) {
    if (base == 8) {
      if (zero_pad == 0) {
        prefix = "0";
        prefix_len = 1;
      }
    } else if (base == 16) {
      prefix = upper ? "0X" : "0x";
      prefix_len = 2;
    }
  }

  int content_len = prefix_len + zero_pad + num_len;
  int padding = spec->width > content_len ? spec->width - content_len : 0;

  char fill_char = ' ';
  if (spec->zero && !spec->minus && !spec->has_precision) {
    fill_char = '0';
  }

  if (fill_char == '0') {
    s21_buf_putstr(str, pos, prefix, prefix_len);
    s21_buf_fill(str, pos, '0', padding);
    s21_buf_fill(str, pos, '0', zero_pad);
    s21_buf_putstr(str, pos, num_buf, num_len);
  } else {
    if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
    s21_buf_putstr(str, pos, prefix, prefix_len);
    s21_buf_fill(str, pos, '0', zero_pad);
    s21_buf_putstr(str, pos, num_buf, num_len);
    if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
  }
}

/* Обработка double -> строка для f/e/E/g/G */
static int s21_dtoa_f(long double val, char* buf, int precision, int hash) {
  int i = 0;
  unsigned long long int_part = (unsigned long long)val;

  /* Целая часть */
  if (int_part == 0) {
    buf[i++] = '0';
  } else {
    char tmp[64];
    int ti = 0;
    while (int_part > 0) {
      tmp[ti++] = '0' + (int)(int_part % 10);
      int_part /= 10;
    }
    for (int j = ti - 1; j >= 0; j--) buf[i++] = tmp[j];
  }

  if (precision > 0 || hash) {
    buf[i++] = '.';
  }

  /* Дробная часть */
  long double frac = val - (unsigned long long)val;
  for (int j = 0; j < precision; j++) {
    frac *= 10.0L;
    int digit = (int)frac;
    buf[i++] = '0' + digit;
    frac -= digit;
  }

  buf[i] = '\0';
  return i;
}

static int s21_dtoa_e(long double val, char* buf, int precision, int upper,
                      int hash) {
  int exp = 0;
  int i = 0;

  if (val != 0.0L) {
    while (val >= 10.0L) {
      val /= 10.0L;
      exp++;
    }
    while (val < 1.0L) {
      val *= 10.0L;
      exp--;
    }
  }

  /* Мантисса */
  i = s21_dtoa_f(val, buf, precision, hash);

  /* Экспонента */
  buf[i++] = upper ? 'E' : 'e';
  buf[i++] = exp >= 0 ? '+' : '-';
  int abs_exp = exp < 0 ? -exp : exp;
  if (abs_exp < 10) {
    buf[i++] = '0';
    buf[i++] = '0' + abs_exp;
  } else if (abs_exp < 100) {
    buf[i++] = '0' + abs_exp / 10;
    buf[i++] = '0' + abs_exp % 10;
  } else {
    buf[i++] = '0' + abs_exp / 100;
    buf[i++] = '0' + (abs_exp / 10) % 10;
    buf[i++] = '0' + abs_exp % 10;
  }

  buf[i] = '\0';
  return i;
}

static void remove_trailing_zeros(char* buf, int* len, int hash) {
  if (hash) return;
  int i = *len - 1;
  while (i > 0 && buf[i] == '0') i--;
  if (buf[i] == '.') i--;
  *len = i + 1;
  buf[*len] = '\0';
}

static void handle_float(char* str, int* pos, FormatSpec* spec, va_list* ap) {
  long double val;
  if (spec->length == 'L') {
    val = va_arg(*ap, long double);
  } else {
    val = (long double)va_arg(*ap, double);
  }

  int negative = 0;
  if (val < 0) {
    negative = 1;
    val = -val;
  }

  /* Проверить inf / nan */
  int is_inf = isinf((double)val);
  int is_nan_val = isnan((double)val);

  char num_buf[512];
  int num_len;

  if (is_inf) {
    const char* inf_str =
        (spec->specifier == 'E' || spec->specifier == 'G') ? "INF" : "inf";
    num_len = 3;
    s21_memcpy(num_buf, inf_str, 4);
  } else if (is_nan_val) {
    const char* nan_str =
        (spec->specifier == 'E' || spec->specifier == 'G') ? "NAN" : "nan";
    num_len = 3;
    s21_memcpy(num_buf, nan_str, 4);
    negative = 0;
  } else {
    int precision = spec->has_precision ? spec->precision : 6;

    if (spec->specifier == 'f') {
      /* Округлить */
      long double rounder = 0.5L;
      for (int i = 0; i < precision; i++) rounder /= 10.0L;
      val += rounder;
      num_len = s21_dtoa_f(val, num_buf, precision, spec->hash);
    } else if (spec->specifier == 'e' || spec->specifier == 'E') {
      long double rounder = 0.5L;
      for (int i = 0; i < precision; i++) rounder /= 10.0L;

      /* Нормализация для округления e */
      int exp_tmp = 0;
      long double val_tmp = val;
      if (val_tmp != 0.0L) {
        while (val_tmp >= 10.0L) {
          val_tmp /= 10.0L;
          exp_tmp++;
        }
        while (val_tmp < 1.0L) {
          val_tmp *= 10.0L;
          exp_tmp--;
        }
      }
      val_tmp += rounder;
      if (val_tmp >= 10.0L) {
        val_tmp /= 10.0L;
        exp_tmp++;
      }

      /* Пересобираем val и генерируем */
      long double reconstructed = val_tmp;
      if (exp_tmp > 0)
        for (int i = 0; i < exp_tmp; i++) reconstructed *= 10.0L;
      else
        for (int i = 0; i < -exp_tmp; i++) reconstructed /= 10.0L;

      num_len = s21_dtoa_e(reconstructed, num_buf, precision,
                           spec->specifier == 'E', spec->hash);
    } else if (spec->specifier == 'g' || spec->specifier == 'G') {
      int P = precision == 0 ? 1 : precision;
      int exp_tmp = 0;
      long double val_tmp = val;
      if (val_tmp != 0.0L) {
        while (val_tmp >= 10.0L) {
          val_tmp /= 10.0L;
          exp_tmp++;
        }
        while (val_tmp < 1.0L) {
          val_tmp *= 10.0L;
          exp_tmp--;
        }
      }

      if (exp_tmp < -4 || exp_tmp >= P) {
        /* e/E формат */
        int e_prec = P - 1;
        if (e_prec < 0) e_prec = 0;
        long double rounder = 0.5L;
        for (int i = 0; i < e_prec; i++) rounder /= 10.0L;
        val_tmp += rounder;
        if (val_tmp >= 10.0L) {
          val_tmp /= 10.0L;
          exp_tmp++;
        }
        long double reconstructed = val_tmp;
        if (exp_tmp > 0)
          for (int i = 0; i < exp_tmp; i++) reconstructed *= 10.0L;
        else
          for (int i = 0; i < -exp_tmp; i++) reconstructed /= 10.0L;

        num_len = s21_dtoa_e(reconstructed, num_buf, e_prec,
                             spec->specifier == 'G', spec->hash);
        /* Удаляем trailing zeros в мантиссе для g/G */
        /* Найдём 'e'/'E' */
        int e_pos = 0;
        for (int i = 0; i < num_len; i++) {
          if (num_buf[i] == 'e' || num_buf[i] == 'E') {
            e_pos = i;
            break;
          }
        }
        if (e_pos > 0 && !spec->hash) {
          /* Удалим trailing zeros перед e */
          int tail = e_pos - 1;
          while (tail > 0 && num_buf[tail] == '0') tail--;
          if (num_buf[tail] == '.') tail--;
          /* Сдвигаем e-часть */
          int e_part_len = num_len - e_pos;
          for (int j = 0; j < e_part_len; j++) {
            num_buf[tail + 1 + j] = num_buf[e_pos + j];
          }
          num_len = tail + 1 + e_part_len;
          num_buf[num_len] = '\0';
        }
      } else {
        /* f формат */
        int f_prec = P - exp_tmp - 1;
        if (f_prec < 0) f_prec = 0;
        long double rounder = 0.5L;
        for (int i = 0; i < f_prec; i++) rounder /= 10.0L;
        val += rounder;
        num_len = s21_dtoa_f(val, num_buf, f_prec, spec->hash);
        remove_trailing_zeros(num_buf, &num_len, spec->hash);
      }
    } else {
      num_len = s21_dtoa_f(val, num_buf, 6, spec->hash);
    }
  }

  /* Знак */
  char sign = 0;
  if (negative)
    sign = '-';
  else if (spec->plus)
    sign = '+';
  else if (spec->space)
    sign = ' ';

  int content_len = num_len + (sign ? 1 : 0);
  int padding = spec->width > content_len ? spec->width - content_len : 0;

  char fill_char = ' ';
  if (spec->zero && !spec->minus && !is_inf && !is_nan_val) {
    fill_char = '0';
  }

  if (fill_char == '0') {
    if (sign) s21_buf_putchar(str, pos, sign);
    s21_buf_fill(str, pos, '0', padding);
    s21_buf_putstr(str, pos, num_buf, num_len);
  } else {
    if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
    if (sign) s21_buf_putchar(str, pos, sign);
    s21_buf_putstr(str, pos, num_buf, num_len);
    if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
  }
}

static void handle_pointer(char* str, int* pos, FormatSpec* spec, va_list* ap) {
  void* ptr = va_arg(*ap, void*);

  if (ptr == S21_NULL) {
    const char* nil_str = "(nil)";
    int slen = 5;
    int padding = spec->width > slen ? spec->width - slen : 0;
    if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
    s21_buf_putstr(str, pos, nil_str, slen);
    if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
  } else {
    unsigned long long uval = (unsigned long long)(uintptr_t)ptr;
    char num_buf[64];
    int num_len = s21_utoa_base(uval, num_buf, 16, 0);

    int content_len = 2 + num_len; /* "0x" + digits */
    int padding = spec->width > content_len ? spec->width - content_len : 0;

    if (!spec->minus) s21_buf_fill(str, pos, ' ', padding);
    s21_buf_putstr(str, pos, "0x", 2);
    s21_buf_putstr(str, pos, num_buf, num_len);
    if (spec->minus) s21_buf_fill(str, pos, ' ', padding);
  }
}

/* ======== Главная функция sprintf ======== */

int s21_sprintf(char* str, const char* format, ...) {
  va_list ap;
  va_start(ap, format);

  int pos = 0;

  while (*format) {
    if (*format != '%') {
      s21_buf_putchar(str, &pos, *format);
      format++;
      continue;
    }
    format++; /* Пропускаем '%' */

    FormatSpec spec = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

    format = parse_flags(format, &spec);
    format = parse_width(format, &spec, &ap);
    format = parse_precision(format, &spec, &ap);
    format = parse_length(format, &spec);

    spec.specifier = *format;
    format++;

    switch (spec.specifier) {
      case 'c':
        handle_char(str, &pos, &spec, &ap);
        break;
      case 'd':
      case 'i':
        handle_int(str, &pos, &spec, &ap);
        break;
      case 'u':
        handle_unsigned(str, &pos, &spec, &ap, 10, 0);
        break;
      case 'o':
        handle_unsigned(str, &pos, &spec, &ap, 8, 0);
        break;
      case 'x':
        handle_unsigned(str, &pos, &spec, &ap, 16, 0);
        break;
      case 'X':
        handle_unsigned(str, &pos, &spec, &ap, 16, 1);
        break;
      case 'f':
      case 'e':
      case 'E':
      case 'g':
      case 'G':
        handle_float(str, &pos, &spec, &ap);
        break;
      case 's':
        handle_string(str, &pos, &spec, &ap);
        break;
      case 'p':
        handle_pointer(str, &pos, &spec, &ap);
        break;
      case 'n': {
        int* np = va_arg(ap, int*);
        if (np) *np = pos;
        break;
      }
      case '%':
        s21_buf_putchar(str, &pos, '%');
        break;
      default:
        s21_buf_putchar(str, &pos, spec.specifier);
        break;
    }
  }

  str[pos] = '\0';
  va_end(ap);
  return pos;
}
