// A tiny test framework for the watch's pure C code, run on the PC.
//
// Each tests/c/test_<name>.c is its own program: it calls the CHECK macros
// and ends main() with `return test_report();`, which exits 1 if any check
// failed. tests/c/run.sh builds and runs them all.

#ifndef QUICKBUS_TEST_H
#define QUICKBUS_TEST_H

#include <stdio.h>
#include <string.h>

static int test_checks;
static int test_failures;

#define CHECK(cond)                                                          \
  do {                                                                       \
    test_checks++;                                                           \
    if (!(cond)) {                                                           \
      test_failures++;                                                       \
      fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__,      \
              #cond);                                                        \
    }                                                                        \
  } while (0)

#define CHECK_INT(actual, expected)                                          \
  do {                                                                       \
    long long a_ = (long long)(actual);                                      \
    long long e_ = (long long)(expected);                                    \
    test_checks++;                                                           \
    if (a_ != e_) {                                                          \
      test_failures++;                                                       \
      fprintf(stderr, "%s:%d: %s is %lld, expected %lld\n", __FILE__,        \
              __LINE__, #actual, a_, e_);                                    \
    }                                                                        \
  } while (0)

#define CHECK_STR(actual, expected)                                          \
  do {                                                                       \
    const char *a_ = (actual);                                               \
    const char *e_ = (expected);                                             \
    test_checks++;                                                           \
    if (a_ == NULL || strcmp(a_, e_) != 0) {                                 \
      test_failures++;                                                       \
      fprintf(stderr, "%s:%d: %s is \"%s\", expected \"%s\"\n", __FILE__,    \
              __LINE__, #actual, a_ ? a_ : "(null)", e_);                    \
    }                                                                        \
  } while (0)

static inline int test_report_named(const char *file) {
  printf("%s: %d checks, %d failed\n", file, test_checks, test_failures);
  return test_failures ? 1 : 0;
}

#define test_report() test_report_named(__FILE__)

#endif
