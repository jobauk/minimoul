#include <ctype.h>
#include <stdlib.h>
#include <string.h>

char* strtoupper(char* str) {
  char* ptr = str;
  while (*str) {
    *str = toupper(*str);
    str++;
  }
  return ptr;
}

char* strtolower(char* str) {
  char* ptr = str;
  while (*str) {
    *str = tolower(*str);
    str++;
  }
  return ptr;
}
