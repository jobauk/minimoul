#include <assert.h>
#include <dirent.h>
#include <ftw.h>
#include <libgen.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/syslimits.h>
#include <sys/ttycom.h>
#include <unistd.h>
#include "ansi.h"
#include "array.h"
#include "process.h"
#include "strutil.h"

// typedefs

typedef struct Failure {
  char* group;
  char* test;
  const char* code;
  int kind;
  struct {
    char* log;
  } compilation;
} Failure;

typedef ArrayList(Failure) FailureArray;

typedef ArraySlice(char*) StringSlice;

typedef struct Exercise {
  const char* name;
  StringSlice files;
} Exercise;

typedef ArraySlice(const Exercise) ExerciseSlice;

typedef ArrayList(Exercise) ExerciseArray;

typedef struct TestModule {
  const char* const name;
  const ExerciseSlice exercises;
} TestModule;

typedef ArraySlice(const TestModule) TestModuleSlice;

typedef ArrayList(char*) StringArray;

// Test configuration

Exercise c08_exercises[] = {
    {"ex01", slice((char*[]){"ft_boolean.h"})},
};

TestModule modules_arr[] = {
    {"c08", slice(c08_exercises)},
};

const TestModuleSlice modules = slice(modules_arr);

// Compiler configuration

#define CC "cc"

char* base_compile_flags[] = {
    "-Wall",
    "-Wextra",
    "-Werror",
    "-fsanitize=address,undefined",
    "-fno-omit-frame-pointer",
    "-fno-sanitize-recover",
    "-fdiagnostics-color=always",
};

char* dylib_compile_flags[] = {
    "-fPIC", "-shared", "-Dmain=__main", "-g", "-O1",
};

char* env[] = {
    "ASAN_OPTIONS="
    "allow_addr2line=1,color=always,print_legend=0,print_summary=1",
    "UBSAN_OPTIONS=color=always",
    "MallocNanoZone=0",
    NULL,
};

// Argument parsing

int strsortcmp(const void* a, const void* b) {
  const char* sa = *(const char* const*)a;
  const char* sb = *(const char* const*)b;
  return strcmp(sa, sb);
}

StringArray prepare_args(int argc, char** argv) {
  StringArray args = arrnew();

  qsort(argv, argc, sizeof(char*), strsortcmp);

  for (int i = 0; i < argc; i++) {
    if (i > 0 && strcmp(argv[i], argv[i - 1]) == 0)
      continue;

    arrpush(&args, argv[i]);
  }

  return args;
}

const TestModule* get_module(const char* name) {
  for (each(module, &modules)) {
    if (strcasecmp(module->name, name) == 0)
      return module;
  }
  assert(0);
}

const Exercise* get_exercise(const TestModule module, const char* name) {
  for (each(exercise, &module.exercises)) {
    if (strcmp(exercise->name, name) == 0)
      return exercise;
  }
  return NULL;
}

int is_module(const char* name) {
  for (each(module, &modules)) {
    if (strcasecmp(module->name, name) == 0)
      return 1;
  }
  return 0;
}

int is_exercise(const TestModule module, const char* name) {
  for (each(exercise, &module.exercises)) {
    if (strcmp(exercise->name, name) == 0)
      return 1;
  }
  return 0;
}

char* get_module_name(StringArray args) {
  for (each(argp, &args)) {
    char* arg = *argp;

    if (*arg == '-') {
      if (is_module(arg + 1))
        return strtolower(arg + 1);
      else {
        printf(C_RED "error: " RESET "unknown argument: '%s'\n", arg);
        exit(EXIT_FAILURE);
      }
      break;
    }
  }

  char cwd[PATH_MAX];
  char* module_name = basename(getcwd(cwd, sizeof(cwd)));

  if (!is_module(module_name)) {
    printf(C_RED "error: " RESET "module '%s' not found\n", module_name);
    exit(EXIT_FAILURE);
  }

  return strtolower(module_name);
}

ExerciseArray get_exercises(const char* module_name, StringArray args) {
  TestModule module = *get_module(module_name);
  ExerciseArray exercises = arrnew();

  for (each(argp, &args)) {
    const char* arg = *argp;

    if (*arg == '-')
      continue;

    const Exercise* exercise = get_exercise(module, arg);
    if (!exercise) {
      printf(C_RED
             "error: " RESET
             "exercise '%s' does not exist or has not yet been implemented\n",
             arg);
      exit(EXIT_FAILURE);
    }

    arrpush(&exercises, *exercise);
  }

  if (exercises.len == 0)
    arrpushn(&exercises, module.exercises.data, module.exercises.len);

  return exercises;
}

// Test preparation

int nftw_cb(const char* path,
            const struct stat* sptr,
            int flag,
            struct FTW* ftwp) {
  (void)sptr;
  (void)flag;
  (void)ftwp;

  if (remove(path) == -1)
    return -1;
  return 0;
}

int rmdir_r(const char* path) {
  return nftw(path, nftw_cb, 10, FTW_DEPTH | FTW_MOUNT | FTW_PHYS);
}

void create_main(const char* outdir,
                 const char* module_name,
                 ExerciseArray exercises) {
  char* mainfile;
  asprintf(&mainfile, "%s/__main__.c", outdir);
  FILE* fp = fopen(mainfile, "w");

  fprintf(fp, "#include <string.h>\n");
  fprintf(fp, "#include \"test_runner.h\"\n\n");

  fprintf(fp, "int main() {\n");

  fprintf(fp, "  return run_tests(\"%s\", (char*[]){", module_name);
  for (each(exercise, &exercises)) {
    fprintf(fp, "\"%s/%s.so\", ", outdir, exercise->name);
  }
  fprintf(fp, "NULL});");

  fprintf(fp, "\n}\n");

  fclose(fp);
}

void print_compile_error(int is_first,
                         const char* module_name,
                         const char* exercise,
                         const char* msg) {
  struct winsize w;
  ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
  int total = w.ws_col;

  if (is_first) {
    char* label;
    int label_len = asprintf(&label, " Compile Errors ");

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
  }

  printf(C_BG_RED C_WHITE BOLD " ERROR " RESET " %s " DIM ">" RESET " %s\n\n",
         module_name, exercise);

  printf("%s\n", msg);

  printf(C_RED);
  for (int i = 0; i < total; i++)
    printf("―");
  printf(RESET "\n\n");
}

void compile_dylib(const char* outdir,
                   const char* pfiles_dir,
                   const char* module_name,
                   ExerciseArray exercises) {
  int has_err = 0;
  int is_err = 0;
  char* err;
  for (each(exercise, &exercises)) {
    char template[] = "/tmp/minimoul.XXXX";
    char* tmpdir = mkdtemp(template);

    StringArray user_files = arrnew();
    for (each(user_file, &exercise->files)) {
      char* file_path;
      asprintf(&file_path, "%s/%s", exercise->name, *user_file);
      arrpush(&user_files, file_path);
    }

    sandbox_execution(
        {
          StringArray args = arrnew();

          char* test_dir;
          asprintf(&test_dir, "%s/tests/%s/%s/.", pfiles_dir, module_name,
                   exercise->name);

          arrpush(&args, "cp");
          arrpush(&args, "-r");
          arrpush(&args, test_dir);
          arrpushn(&args, user_files.data, user_files.len);
          arrpush(&args, tmpdir);
          arrpush(&args, NULL);

          execv("/bin/cp", args.data);

          _exit(EXIT_FAILURE);
        },
        NULL, &err);

    int status = sandbox_execution(
        {
          chdir(tmpdir);

          StringArray args = arrnew();

          char* outfile;
          char* process_c;
          char* test_runner_c;
          char* include_lib;
          char* include_test_runner;
          asprintf(&outfile, "%s/%s.so", outdir, exercise->name);
          asprintf(&process_c, "%s/lib/process.c", pfiles_dir);
          asprintf(&test_runner_c, "%s/test_runner/test_runner.c", pfiles_dir);
          asprintf(&include_lib, "-I%s/lib", pfiles_dir);
          asprintf(&include_test_runner, "-I%s/test_runner", pfiles_dir);

          arrpush(&args, CC);
          arrpushn(&args, base_compile_flags, ARRAY_LEN(base_compile_flags));
          arrpushn(&args, dylib_compile_flags, ARRAY_LEN(dylib_compile_flags));

          DIR* dir = opendir(".");
          struct dirent* de;
          while ((de = readdir(dir))) {
            if (de->d_namlen > 2 &&
                strcmp(de->d_name + de->d_namlen - 2, ".c") == 0)
              arrpush(&args, strdup(de->d_name));
          }
          closedir(dir);

          arrpush(&args, process_c);
          arrpush(&args, test_runner_c);

          for (each(file, &exercise->files)) {
            if (strlen(*file) > 2 &&
                strcmp(*file + strlen(*file) - 2, ".c") == 0)
              arrpush(&args, *file);
          }

          arrpush(&args, "-include");
          arrpush(&args, "symbols.h");

          arrpush(&args, include_lib);
          arrpush(&args, include_test_runner);

          arrpush(&args, "-o");
          arrpush(&args, outfile);
          arrpush(&args, NULL);

          execvp(CC, args.data);

          _exit(EXIT_FAILURE);
        },
        NULL, &err);

    is_err = ISFAILURE(status);
    if (is_err) {
      print_compile_error(!has_err, module_name, exercise->name, err);
      has_err = 1;
    }

    rmdir_r(tmpdir);
    free(err);
  }

  if (is_err) {
    rmdir_r(outdir);
    exit(EXIT_FAILURE);
  }
}

int main(int argc, char** argv) {
  (void)argc;

  StringArray args = prepare_args(argc - 1, argv + 1);

  char* module_name = get_module_name(args);
  ExerciseArray exercises = get_exercises(module_name, args);

  // printf("failures = %zu\n", exercises.len);
  // FailureArray failures = test_compile(exercises);

  char template[] = "/tmp/minimoul.XXXX";
  char* tmpdir = mkdtemp(template);

  if (!tmpdir) {
    perror("Failed to create dir");
    exit(EXIT_FAILURE);
  }

  // if (failures.len) {
  //   printf("failed to compile\n");
  //   exit(EXIT_FAILURE);
  // }

  // if (failures.len)
  //   create_main(tmpdir, module_name, (ExerciseArray)arrnew(), failures);
  create_main(tmpdir, module_name, exercises);
  compile_dylib(tmpdir, "/Users/Job/source/codam/minimoul", module_name,
                exercises);

  char* err;
  sandbox_execution(
      {
        StringArray args = arrnew();

        chdir(tmpdir);

        arrpush(&args, CC);
        arrpushn(&args, base_compile_flags, ARRAY_LEN(base_compile_flags));

        arrpush(&args, "__main__.c");
        arrpush(&args,
                "/Users/Job/source/codam/minimoul/test_runner/test_runner.c");
        arrpush(&args, "-I/Users/Job/source/codam/minimoul/lib");
        arrpush(&args, "-I/Users/Job/source/codam/minimoul/test_runner");
        arrpush(&args, "-o");
        arrpush(&args, module_name);
        arrpush(&args, NULL);

        execvp(CC, args.data);

        _exit(EXIT_FAILURE);
      },
      NULL, &err);

  pid_t pid = fork();

  if (pid == 0) {
    chdir(tmpdir);

    execle(module_name, module_name, NULL, env);

    _exit(EXIT_FAILURE);
  }

  waitpid(pid, NULL, 0);
  rmdir_r(tmpdir);
}
