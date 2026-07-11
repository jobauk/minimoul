#include "test_runner.h"
#include <ctype.h>
#include <dlfcn.h>
#include <stdio.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <sys/ttycom.h>
#include <unistd.h>
#include "ansi.h"

ErrorKind clean_error_msg(char** out, char* msg) {
  ErrorKind kind = UnknownError;
  char* cleaned = msg;
  if (!cleaned) {
    *out = NULL;
    return kind;
  }

  if (strstr(msg, "AddressSanitizer"))
    kind = ASanError;
  else if (strstr(msg, "UndefinedBehaviorSanitizer"))
    kind = UBSanError;

  switch (kind) {
    case ASanError: {
      const char* tag = "ERROR: AddressSanitizer: ";
      char* startstart = strstr(cleaned, tag);
      if (startstart)
        cleaned = startstart + strlen(tag);

      char* line = strstr(cleaned, "\n    #0 0x");
      char* end = line + 1;
      int line_count = 0;

      while (line && line[0] && line[1] && line[2] && line[3] && line[4]) {
        end = line + 1;

        while (isspace(*line))
          line++;

        if (line[0] != '#')
          break;
        if (line[1] != line_count + '0')
          break;
        if (line[2] != ' ')
          break;
        if (line[3] != '0')
          break;
        if (line[4] != 'x')
          break;

        line_count++;
        line = strchr(line + 5, '\n');
      }

      *end = '\0';

      const char* prefix = C_RED BOLD;
      size_t prefix_len = strlen(prefix);

      size_t size = sizeof(char) * (prefix_len + strlen(cleaned)) + 1;
      char* dup = malloc(size);

      strlcpy(dup, prefix, size);
      strlcpy(dup + prefix_len, cleaned, size);

      *out = dup;
      break;
    }
    case UBSanError: {
      char* end = strstr(cleaned, "SUMMARY:");
      if (end)
        *end = '\0';
      *out = strdup(cleaned);
      break;
    }
    default:
      *out = strdup(cleaned);
      break;
  }

  return kind;
}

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

  for (each(result, &group.test_results)) {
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
  for (each(group, &ctx.groups)) {
    print_group_results(ctx.module, *group);
  }
}

void print_assertion_failure(AssertionFailure failure) {
  if (failure.expected) {
    printf(C_GREEN "- %s\n" RESET, failure.expected);
    printf(C_RED "+ %s\n\n" RESET, failure.received);
  }

  if (failure.diff)
    printf("%s\n\n", failure.diff);
}

void print_timeout_failure(TimeoutFailure failure) {
  printf(C_RED "Execution timed out in %s\n\n" RESET, failure.timeout);
}

void print_sanitizer_failure(SanitizerFailure failure) {
  printf("%s\n", failure.log);
}

void print_failures(const char* module, FailureArray failures) {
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

  for (each(failure, &failures)) {
    printf(C_BG_RED C_WHITE BOLD " FAIL " RESET " %s " DIM ">" RESET " %s " DIM
                                 ">" RESET " %s\n\n",
           module, failure->group, failure->test);

    if (failure->code)
      printf(C_CYAN ">" RESET BOLD " %s\n\n" RESET, failure->code);

    switch (failure->kind) {
      case KindAssertionFailure:
        print_assertion_failure(failure->assertion);
        break;
      case KindTimeoutFailure:
        print_timeout_failure(failure->timeout);
        break;
        break;
      case KindSanitizerFailure:
        print_sanitizer_failure(failure->sanitizer);
        break;
      case KindUnknownFailure:
        printf(C_RED BOLD "Unknown failure\n\n" RESET);
        break;
    }

    printf(C_RED);
    for (int i = 0; i < total; i++)
      printf("―");
    printf(RESET "\n\n");
  }
}

void print_summary(TestContext ctx) {
  unsigned int total_tests = 0;
  unsigned int total_failed = 0;
  for (each(group, &ctx.groups)) {
    total_tests += group->n_tests;
    total_failed += group->n_failed;
  }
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

#define disable_output()                     \
  int saved_stdout = dup(STDOUT_FILENO);     \
  int saved_stderr = dup(STDERR_FILENO);     \
                                             \
  int devnull = open("/dev/null", O_WRONLY); \
                                             \
  dup2(devnull, STDOUT_FILENO);              \
  dup2(devnull, STDERR_FILENO);              \
                                             \
  close(devnull);

#define enable_output()              \
  fflush(stdout);                    \
  fflush(stderr);                    \
                                     \
  dup2(saved_stdout, STDOUT_FILENO); \
  dup2(saved_stderr, STDERR_FILENO); \
                                     \
  close(saved_stdout);               \
  close(saved_stderr);

typedef void (*t_test)(TestContext* ctx);

void run_test(char* dylib, TestContext* ctx) {
  void* handle = dlopen(dylib, RTLD_NOW);
  if (!handle) {
    printf("no handle\n");
    return;
  }

  t_test test = dlsym(handle, "test_fn");
  if (!test) {
    printf("no test fn\n");
    return;
  }

  test(ctx);
  dlclose(handle);
}

int run_tests(const char* module, char** dylib_paths) {
  TestContext ctx = {
      .module = module,
      .groups = arrnew(),
      .failures = arrnew(),
  };

  disable_output();
  while (*dylib_paths) {
    run_test(*dylib_paths++, &ctx);
  }
  enable_output();

  print_results(ctx);
  if (ctx.failures.len > 0)
    print_failures(ctx.module, ctx.failures);
  print_summary(ctx);

  return ctx.failures.len > 0 ? EXIT_FAILURE : EXIT_SUCCESS;
}
