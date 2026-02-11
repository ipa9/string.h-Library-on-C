#include "s21_string.h"

/* 1. memchr — поиск первого вхождения символа c в первых n байтах */
void* s21_memchr(const void* str, int c, s21_size_t n) {
  const unsigned char* p = (const unsigned char*)str;
  void* result = S21_NULL;
  for (s21_size_t i = 0; i < n && result == S21_NULL; i++) {
    if (p[i] == (unsigned char)c) {
      result = (void*)(p + i);
    }
  }
  return result;
}

/* 2. memcmp — сравнение первых n байтов str1 и str2 */
int s21_memcmp(const void* str1, const void* str2, s21_size_t n) {
  const unsigned char* p1 = (const unsigned char*)str1;
  const unsigned char* p2 = (const unsigned char*)str2;
  int result = 0;
  for (s21_size_t i = 0; i < n && result == 0; i++) {
    result = p1[i] - p2[i];
  }
  return result;
}

/* 3. memcpy — копирование n символов из src в dest */
void* s21_memcpy(void* dest, const void* src, s21_size_t n) {
  unsigned char* d = (unsigned char*)dest;
  const unsigned char* s = (const unsigned char*)src;
  for (s21_size_t i = 0; i < n; i++) {
    d[i] = s[i];
  }
  return dest;
}

/* 4. memset — заполнение первых n байтов символом c */
void* s21_memset(void* str, int c, s21_size_t n) {
  unsigned char* p = (unsigned char*)str;
  for (s21_size_t i = 0; i < n; i++) {
    p[i] = (unsigned char)c;
  }
  return str;
}

/* 5. strncat — добавление до n символов src в конец dest */
char* s21_strncat(char* dest, const char* src, s21_size_t n) {
  s21_size_t dest_len = s21_strlen(dest);
  s21_size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++) {
    dest[dest_len + i] = src[i];
  }
  dest[dest_len + i] = '\0';
  return dest;
}

/* 6. strchr — поиск первого вхождения символа c */
char* s21_strchr(const char* str, int c) {
  char* result = S21_NULL;
  while (*str != '\0' && result == S21_NULL) {
    if (*str == (char)c) {
      result = (char*)str;
    }
    str++;
  }
  if ((char)c == '\0') {
    result = (char*)str;
  }
  return result;
}

/* 7. strncmp — сравнение не более первых n байтов */
int s21_strncmp(const char* str1, const char* str2, s21_size_t n) {
  int result = 0;
  for (s21_size_t i = 0; i < n && result == 0; i++) {
    result = (unsigned char)str1[i] - (unsigned char)str2[i];
    if (str1[i] == '\0') break;
  }
  return result;
}

/* 8. strncpy — копирование до n символов из src в dest */
char* s21_strncpy(char* dest, const char* src, s21_size_t n) {
  s21_size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++) {
    dest[i] = src[i];
  }
  for (; i < n; i++) {
    dest[i] = '\0';
  }
  return dest;
}

/* 9. strcspn — длина начального сегмента str1 без символов из str2 */
s21_size_t s21_strcspn(const char* str1, const char* str2) {
  s21_size_t count = 0;
  int found = 0;
  while (str1[count] != '\0' && !found) {
    for (const char* p = str2; *p != '\0'; p++) {
      if (str1[count] == *p) {
        found = 1;
      }
    }
    if (!found) count++;
  }
  return count;
}

/* 10. strlen — длина строки */
s21_size_t s21_strlen(const char* str) {
  s21_size_t len = 0;
  while (str[len] != '\0') {
    len++;
  }
  return len;
}

/* 11. strpbrk — первый символ str1, входящий в str2 */
char* s21_strpbrk(const char* str1, const char* str2) {
  char* result = S21_NULL;
  while (*str1 != '\0' && result == S21_NULL) {
    for (const char* p = str2; *p != '\0'; p++) {
      if (*str1 == *p) {
        result = (char*)str1;
      }
    }
    str1++;
  }
  return result;
}

/* 12. strrchr — поиск последнего вхождения символа c */
char* s21_strrchr(const char* str, int c) {
  char* result = S21_NULL;
  s21_size_t len = s21_strlen(str);
  for (s21_size_t i = len + 1; i > 0; i--) {
    if (str[i - 1] == (char)c) {
      result = (char*)&str[i - 1];
      break;
    }
  }
  return result;
}

/* 13. strstr — первое вхождение needle в haystack */
char* s21_strstr(const char* haystack, const char* needle) {
  char* result = S21_NULL;
  if (*needle == '\0') {
    result = (char*)haystack;
  } else {
    s21_size_t needle_len = s21_strlen(needle);
    while (*haystack != '\0' && result == S21_NULL) {
      if (s21_strncmp(haystack, needle, needle_len) == 0) {
        result = (char*)haystack;
      }
      haystack++;
    }
  }
  return result;
}

/* 14. strtok — разбиение строки на токены */
char* s21_strtok(char* str, const char* delim) {
  static char* last = S21_NULL;
  char* result = S21_NULL;

  if (str != S21_NULL) {
    last = str;
  }

  if (last != S21_NULL) {
    /* Пропускаем ведущие разделители */
    while (*last != '\0' && s21_strchr(delim, *last) != S21_NULL) {
      last++;
    }

    if (*last != '\0') {
      result = last;
      /* Ищем конец токена */
      while (*last != '\0' && s21_strchr(delim, *last) == S21_NULL) {
        last++;
      }
      if (*last != '\0') {
        *last = '\0';
        last++;
      }
    } else {
      last = S21_NULL;
    }
  }

  return result;
}
