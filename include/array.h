#ifndef ARRAY_H
#define ARRAY_H

#include <stddef.h>
#include <stdlib.h>

#define GET_MACRO(_1, _2, NAME, ...) NAME

#define ArrayList(T) \
  struct {           \
    T* data;         \
    size_t len;      \
    size_t cap;      \
  }

#define arrnew()    \
  {                 \
      .data = NULL, \
      .len = 0,     \
      .cap = 0,     \
  }

#define arrpush(arr, value)                                        \
  do {                                                             \
    if (arr.len == arr.cap) {                                      \
      arr.cap = arr.cap ? arr.cap * 2 : 16;                        \
      arr.data = realloc(arr.data, sizeof(*(arr).data) * arr.cap); \
    }                                                              \
    arr.data[arr.len++] = value;                                   \
  } while (0)

#define arrfree(...) GET_MACRO(__VA_ARGS__, arrfree2, arrfree1)(__VA_ARGS__)

#define arrfree1(arr) free(arr.data)

#define arrfree2(arr, free_fn) \
  do {                         \
    foreach (el, arr) {        \
      free_fn(*el);            \
    }                          \
    free(arr.data);            \
  } while (0)

#define foreach(el, arr)                       \
  for (__typeof__((arr).data) el = (arr).data; \
       arr.data && el < arr.data + arr.len; el++)

#endif
