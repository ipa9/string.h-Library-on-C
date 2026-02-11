#include "s21_string.h"

void* s21_to_upper(const char* str) {
  if (str == S21_NULL) return S21_NULL;

  s21_size_t len = s21_strlen(str);
  char* result = (char*)malloc((len + 1) * sizeof(char));

  if (result != S21_NULL) {
    for (s21_size_t i = 0; i <= len; i++) {
      if (str[i] >= 'a' && str[i] <= 'z')
        result[i] = str[i] - 32;
      else
        result[i] = str[i];
    }
  }

  return (void*)result;
}

void* s21_to_lower(const char* str) {
  if (str == S21_NULL) return S21_NULL;

  s21_size_t len = s21_strlen(str);
  char* result = (char*)malloc((len + 1) * sizeof(char));

  if (result != S21_NULL) {
    for (s21_size_t i = 0; i <= len; i++) {
      if (str[i] >= 'A' && str[i] <= 'Z')
        result[i] = str[i] + 32;
      else
        result[i] = str[i];
    }
  }

  return (void*)result;
}

void* s21_insert(const char* src, const char* str, s21_size_t start_index) {
  if (src == S21_NULL || str == S21_NULL) return S21_NULL;

  s21_size_t src_len = s21_strlen(src);
  s21_size_t str_len = s21_strlen(str);

  if (start_index > src_len) return S21_NULL;

  s21_size_t new_len = src_len + str_len;
  char* result = (char*)malloc((new_len + 1) * sizeof(char));

  if (result != S21_NULL) {
    s21_memcpy(result, src, start_index);
    s21_memcpy(result + start_index, str, str_len);
    s21_memcpy(result + start_index + str_len, src + start_index,
               src_len - start_index);
    result[new_len] = '\0';
  }

  return (void*)result;
}

void* s21_trim(const char* src, const char* trim_chars) {
  if (src == S21_NULL) return S21_NULL;

  const char* default_chars = " \t\n\r\f\v";
  if (trim_chars == S21_NULL || *trim_chars == '\0') {
    trim_chars = default_chars;
  }

  s21_size_t src_len = s21_strlen(src);
  s21_size_t start = 0;
  s21_size_t end = src_len;

  while (start < src_len && s21_strchr(trim_chars, src[start]) != S21_NULL) {
    start++;
  }

  while (end > start && s21_strchr(trim_chars, src[end - 1]) != S21_NULL) {
    end--;
  }

  s21_size_t new_len = end - start;
  char* result = (char*)malloc((new_len + 1) * sizeof(char));

  if (result != S21_NULL) {
    s21_memcpy(result, src + start, new_len);
    result[new_len] = '\0';
  }

  return (void*)result;
}
