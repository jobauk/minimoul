#ifndef TEST_MACRO_H
#define TEST_MACRO_H

#include <stdbool.h>
#include <stdio.h>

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

// assertion macros

#define expect_eq(format, lhs, rhs)             \
  {                                             \
    if (lhs != rhs) {                           \
      AssertionFailure failure = {              \
          .group = group.name,                  \
          .test = result.description,           \
          .code = stringify(lhs),               \
      };                                        \
      asprintf(&failure.expected, format, rhs); \
      asprintf(&failure.received, format, lhs); \
      result.failed = true;                     \
      arrpush(ctx->failures, failure);          \
    }                                           \
  }

#endif
