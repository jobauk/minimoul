#ifndef ARRAY_H
#define ARRAY_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define ARRAY_DEFAULT_CAP 16

#define GET_MACRO(_1, _2, NAME, ...) NAME

#define ARRAY_LEN(arr) (sizeof((arr)) / sizeof((arr)[0]))

#define MAX(a, b) ((a) > (b) ? (a) : (b))

#define ArrayList(T) \
  struct {           \
    T* data;         \
    size_t len;      \
    size_t cap;      \
  }

#define ArraySlice(T) \
  struct {            \
    T* data;          \
    size_t len;       \
  }

#define arrnew()    \
  {                 \
      .data = NULL, \
      .len = 0,     \
      .cap = 0,     \
  }

#define slice(arr)             \
  {                            \
      .data = (arr),           \
      .len = ARRAY_LEN((arr)), \
  }

#define arrpush(arr, value)                                             \
  do {                                                                  \
    if ((arr)->len == (arr)->cap) {                                     \
      size_t new_cap = (arr)->cap ? (arr)->cap * 2 : ARRAY_DEFAULT_CAP; \
      __typeof__((arr)->data) new_data =                                \
          realloc((arr)->data, sizeof(*(arr)->data) * new_cap);         \
                                                                        \
      if (!new_data)                                                    \
        break;                                                          \
                                                                        \
      (arr)->data = new_data;                                           \
      (arr)->cap = new_cap;                                             \
    }                                                                   \
                                                                        \
    (arr)->data[(arr)->len++] = value;                                  \
  } while (0)

#define arrpushn(arr, values, n)                                        \
  do {                                                                  \
    size_t needed = (arr)->len + n;                                     \
                                                                        \
    if (needed > (arr)->cap) {                                          \
      size_t new_cap =                                                  \
          MAX(needed, (arr)->cap ? (arr)->cap * 2 : ARRAY_DEFAULT_CAP); \
      __typeof__((arr)->data) new_data =                                \
          realloc((arr)->data, sizeof(*(arr)->data) * new_cap);         \
                                                                        \
      if (!new_data)                                                    \
        break;                                                          \
                                                                        \
      (arr)->data = new_data;                                           \
      (arr)->cap = new_cap;                                             \
    }                                                                   \
                                                                        \
    memcpy((arr)->data + (arr)->len, values, sizeof(*(arr)->data) * n); \
    (arr)->len += n;                                                    \
  } while (0)

#define arrfree(...) GET_MACRO(__VA_ARGS__, arrfree2, arrfree1)(__VA_ARGS__)

#define arrfree1(arr) free(arr->data)

#define arrfree2(arr, free_fn) \
  do {                         \
    foreach (el, arr) {        \
      free_fn(*el);            \
    }                          \
    free(arr->data);           \
  } while (0)

#define each(el, arr)                          \
  __typeof__(*(arr)->data)* el = (arr)->data;  \
  (arr)->data&& el < (arr)->data + (arr)->len; \
  el++

#endif
