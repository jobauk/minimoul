#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <stdbool.h>
#include "array.h"

typedef struct TestResult {
  const char* description;
  bool failed;
} TestResult;

typedef struct AssertionFailure {
  const char* group;
  const char* test;
  const char* code;
  char* expected;
  char* received;
  char* diff;
} AssertionFailure;

typedef ArrayList(TestResult) TestResultArray;

typedef ArrayList(AssertionFailure) AssertionFailureArray;

typedef struct TestGroup {
  const char* name;
  unsigned int n_tests;
  unsigned int n_failed;
  TestResultArray test_results;
} TestGroup;

typedef ArrayList(TestGroup) TestGroupArray;

typedef struct TestContext {
  const char* const module;
  TestGroupArray groups;
  AssertionFailureArray failures;
} TestContext;

typedef void (*TestFn)(TestContext* ctx);

typedef ArrayList(TestFn) TestFnArray;

void run_tests(const char* module, TestFnArray test_fns);

#endif
