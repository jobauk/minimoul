#ifndef TEST_MACRO_H
#define TEST_MACRO_H

#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include "array.h"
#include "process.h"

#define describe(module, stmt)    \
  {                               \
    TestGroup group = {           \
        .name = strdup(module),   \
        .n_tests = 0,             \
        .n_failed = 0,            \
        .test_results = arrnew(), \
    };                            \
    stmt;                         \
    arrpush(&ctx->groups, group); \
  }

#define test(desc, stmt)                  \
  {                                       \
    TestResult result = {                 \
        .description = strdup(desc),      \
        .failed = false,                  \
    };                                    \
    stmt;                                 \
    group.n_tests++;                      \
    if (result.failed)                    \
      group.n_failed++;                   \
    arrpush(&group.test_results, result); \
  }

// utilities

#define stringify(expr) #expr

#define report_failure(code_str, __failure) \
  {                                         \
    Failure failure = {                     \
        .group = group.name,                \
        .test = result.description,         \
        .code = strdup(code_str),           \
        .kind = KindUnknownFailure,         \
    };                                      \
    __failure;                              \
    result.failed = true;                   \
    arrpush(&ctx->failures, failure);       \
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

#define assert_eq(format, stmt, expected_val)                 \
  {                                                           \
    char* err;                                                \
    int status = sandbox_execution((void)(stmt), NULL, &err); \
    ErrorKind kind = clean_error_msg(&err, err);              \
    if (ISFAILURE(status) && err) {                           \
      report_error_failure(stmt, err, kind);                  \
    } else if ((stmt) != (expected_val)) {                    \
      report_assertion_failure(format, stmt, expected_val);   \
    }                                                         \
  }

#endif
