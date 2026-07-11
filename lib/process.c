#include "process.h"

char* read_file(FILE* file) {
  fseek(file, 0, SEEK_END);
  long size = ftell(file);

  char* buf = malloc(sizeof(char) * (size + 1));

  rewind(file);
  size_t len = fread(buf, sizeof(char), size, file);
  buf[len] = '\0';

  return buf;
}
