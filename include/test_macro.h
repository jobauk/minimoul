#ifndef TEST_MACRO_H
#define TEST_MACRO_H

#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>

#define describe(module, stmt)    \
  {                               \
    TestGroup group = {           \
        .name = module,           \
        .n_tests = 0,             \
        .n_failed = 0,            \
        .test_results = arrnew(), \
    };                            \
    stmt;                         \
    arrpush(ctx->groups, group);  \
  }

#define test(desc, stmt)                 \
  {                                      \
    TestResult result = {                \
        .description = desc,             \
        .failed = false,                 \
    };                                   \
    stmt;                                \
    group.n_tests++;                     \
    if (result.failed)                   \
      group.n_failed++;                  \
    arrpush(group.test_results, result); \
  }

// utilities

#define stringify(expr) #expr

#define sandbox(err, stmt)                                                   \
  ({                                                                         \
    int is_err = 0;                                                          \
    int status;                                                              \
    int fd[2];                                                               \
                                                                             \
    char buf[1024] = {};                                                     \
                                                                             \
    if (pipe(fd) != -1) {                                                    \
      pid_t pid = fork();                                                    \
                                                                             \
      if (pid != -1) {                                                       \
        if (pid == 0) {                                                      \
          close(fd[0]);                                                      \
          dup2(fd[1], STDERR_FILENO);                                        \
          close(fd[1]);                                                      \
                                                                             \
          (stmt);                                                            \
          exit(EXIT_SUCCESS);                                                \
        }                                                                    \
                                                                             \
        close(fd[1]);                                                        \
                                                                             \
        waitpid(pid, &status, 0);                                            \
                                                                             \
        is_err = WIFSIGNALED(status) ||                                      \
                 (WIFEXITED(status) && WEXITSTATUS(status) != EXIT_SUCCESS); \
                                                                             \
        size_t len = read(fd[0], buf, sizeof(buf));                          \
        buf[len < sizeof(buf) ? len : len - 1] = '\0';                       \
                                                                             \
        close(fd[0]);                                                        \
      }                                                                      \
    }                                                                        \
                                                                             \
    *err = NULL;                                                             \
    is_err ? clean_error_msg(err, buf) : UnknownError;                       \
  })

#define report_failure(code_str, __failure) \
  {                                         \
    Failure failure = {                     \
        .group = group.name,                \
        .test = result.description,         \
        .code = code_str,                   \
    };                                      \
    __failure;                              \
    result.failed = true;                   \
    arrpush(ctx->failures, failure);        \
  }

#define report_assertion_failure(format, stmt, expected_val)     \
  report_failure(stringify(stmt), {                              \
    failure.kind = KindAssertionFailure;                         \
    asprintf(&failure.assertion.expected, format, expected_val); \
    asprintf(&failure.assertion.received, format, stmt);         \
  });

#define report_error_failure(stmt, err, err_kind)                              \
  switch (err_kind) {                                                          \
    case ASanError:                                                            \
      report_failure(stringify(stmt), {                                        \
        failure.kind = KindSanitizerFailure;                                   \
        failure.sanitizer.kind = Address;                                      \
        failure.sanitizer.log = err;                                           \
      });                                                                      \
      break;                                                                   \
    case UBSanError:                                                           \
      report_failure(stringify(stmt), {                                        \
        failure.kind = KindSanitizerFailure;                                   \
        failure.sanitizer.kind = UndefinedBehavior;                            \
        failure.sanitizer.log = err;                                           \
      });                                                                      \
      break;                                                                   \
    case UnknownError:                                                         \
      report_failure(stringify(stmt), { failure.kind = KindUnknownFailure; }); \
      break;                                                                   \
  }

// assertion macros

#define expect_eq(format, stmt, expected_val)               \
  {                                                         \
    char* err;                                              \
    ErrorKind kind = sandbox(&err, (stmt));                 \
    if (err) {                                              \
      report_error_failure(stmt, err, kind);                \
    } else if ((stmt) != (expected_val)) {                  \
      report_assertion_failure(format, stmt, expected_val); \
    }                                                       \
  }

#endif
