#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <stdbool.h>
#include "array.h"

typedef struct TestResult {
  const char* description;
  bool failed;
} TestResult;

typedef ArrayList(TestResult) TestResultArray;

typedef struct TestGroup {
  const char* name;
  unsigned int n_tests;
  unsigned int n_failed;
  TestResultArray test_results;
} TestGroup;

typedef ArrayList(TestGroup) TestGroupArray;

typedef enum FailureKind {
  KindAssertionFailure,
  KindTimeoutFailure,
  KindCompilationFailure,
  KindSanitizerFailure,
  KindUnknownFailure
} FailureKind;

typedef struct AssertionFailure {
  char* expected;
  char* received;
  char* diff;
} AssertionFailure;

typedef struct TimeoutFailure {
  char* timeout;
} TimeoutFailure;

typedef struct CompilationFailure {
  char* log;
} CompilationFailure;

typedef struct SanitizerFailure {
  enum { Address, UndefinedBehavior } kind;
  char* log;
} SanitizerFailure;

typedef struct Failure {
  const char* group;
  const char* test;
  const char* code;
  FailureKind kind;
  union {
    AssertionFailure assertion;
    TimeoutFailure timeout;
    CompilationFailure compilation;
    SanitizerFailure sanitizer;
  };
} Failure;

typedef ArrayList(Failure) FailureArray;

typedef struct TestContext {
  const char* const module;
  TestGroupArray groups;
  FailureArray failures;
} TestContext;

typedef void (*TestFn)(TestContext* ctx);

void run_tests(const char* module, TestFn* test_fns);

typedef enum ErrorKind { ASanError, UBSanError, UnknownError } ErrorKind;

ErrorKind clean_error_msg(char** err, char* msg);

#endif
