#include "test_runner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/ttycom.h>
#include <unistd.h>
#include "ansi.h"
#include "array.h"

void print_group_results(const char* module, TestGroup group) {
  if (group.n_failed > 0)
    printf(C_RED);
  else
    printf(C_GREEN);
  printf(F_POINTER RESET " %s " DIM ">" RESET " %s ", module, group.name);

  printf(DIM "(%d %s | " RESET, group.n_tests,
         group.n_tests > 1 ? "tests" : "test");
  if (group.n_failed > 0)
    printf(C_RED);
  else
    printf(C_GREEN);
  printf("%d failed" RESET DIM ")\n" RESET, group.n_failed);

  foreach (result, group.test_results) {
    printf("%2s", "");
    if (result->failed)
      printf(C_RED F_CROSS);
    else
      printf(C_GREEN F_CHECK);
    printf(" %s\n" RESET, result->description);
  }

  printf("\n");
}

void print_results(TestContext ctx) {
  foreach (group, ctx.groups) {
    print_group_results(ctx.module, *group);
  }
}

void print_failures(const char* module, AssertionFailureArray failures) {
  struct winsize w;
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

  char* label;
  int label_len = asprintf(&label, " Failed Tests %zu ", failures.len);

  int total = w.ws_col;
  int left = (total - label_len) / 2;
  int right = total - left - label_len;

  printf(C_RED);
  for (int i = 0; i < left; i++)
    printf("―");
  printf(RESET);

  printf(C_BG_RED C_WHITE BOLD "%s" RESET, label);

  printf(C_RED);
  for (int i = 0; i < right; i++)
    printf("―");
  printf(RESET);
  printf("\n\n");

  foreach (failure, failures) {
    printf(C_BG_RED C_WHITE BOLD " FAIL " RESET " %s " DIM ">" RESET " %s " DIM
                                 ">" RESET " %s\n\n",
           module, failure->group, failure->test);

    if (failure->code)
      printf(C_CYAN ">" RESET BOLD " %s\n\n" RESET, failure->code);

    if (failure->expected) {
      printf(C_GREEN "- %s\n" RESET, failure->expected);
      printf(C_RED "+ %s\n\n" RESET, failure->received);
    }

    if (failure->diff)
      printf("%s", failure->diff);

    printf(C_RED);
    for (int i = 0; i < total; i++)
      printf("―");
    printf(RESET "\n\n");
  }
}

void print_summary(TestContext ctx) {
  unsigned int total_tests = 0;
  foreach (group, ctx.groups) {
    total_tests += group->n_tests;
  }

  unsigned int total_failed = ctx.failures.len;
  unsigned int total_passed = total_tests - total_failed;

  if (total_failed > 0)
    printf(C_BG_RED C_WHITE BOLD " FAIL " RESET);
  else
    printf(C_BG_GREEN C_BLACK BOLD " PASS " RESET);
  printf(" %d %s" DIM " | " RESET C_GREEN "%d passed" RESET DIM
         " | " RESET C_RED "%d failed\n" RESET,
         total_tests, total_tests > 1 ? "tests" : "test", total_passed,
         total_failed);
}

void run_tests(const char* module, TestFnArray test_fns) {
  TestContext ctx = {
      .module = module,
      .groups = arrnew(),
      .failures = arrnew(),
  };

  foreach (test_fn, test_fns) {
    (*test_fn)(&ctx);
  }

  print_results(ctx);
  if (ctx.failures.len > 0)
    print_failures(ctx.module, ctx.failures);
  print_summary(ctx);
}
