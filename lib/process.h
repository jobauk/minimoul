#ifndef PROCESS_H
#define PROCESS_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

char* read_file(FILE* file);

#define sandbox_execution(stmt, stdout_buf, stderr_buf) \
  ({                                                    \
    FILE* outf = tmpfile();                             \
    FILE* errf = tmpfile();                             \
    if (!outf || !errf)                                 \
      exit(EXIT_FAILURE);                               \
                                                        \
    pid_t pid = fork();                                 \
    if (pid == -1)                                      \
      exit(EXIT_FAILURE);                               \
                                                        \
    if (pid == 0) {                                     \
      dup2(fileno(outf), STDOUT_FILENO);                \
      dup2(fileno(errf), STDERR_FILENO);                \
      fclose(outf);                                     \
      fclose(errf);                                     \
                                                        \
      stmt;                                             \
                                                        \
      fflush(stdout);                                   \
      fflush(stderr);                                   \
      _exit(EXIT_SUCCESS);                              \
    }                                                   \
    int status;                                         \
    waitpid(pid, &status, 0);                           \
                                                        \
    char** out_dest = (stdout_buf);                     \
    char** err_dest = (stderr_buf);                     \
                                                        \
    if (out_dest)                                       \
      *(out_dest) = read_file(outf);                    \
                                                        \
    if (err_dest)                                       \
      *(err_dest) = read_file(errf);                    \
                                                        \
    fclose(outf);                                       \
    fclose(errf);                                       \
                                                        \
    status;                                             \
  })

#define ISFAILURE(status) \
  (WIFSIGNALED(status) || \
   (WIFEXITED(status) && WEXITSTATUS(status) != EXIT_SUCCESS))

#endif
