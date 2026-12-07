/*
 * TestCracks - Sample Tests
 * Cross-platform (Windows + POSIX)
 *
 * Build:
 *   cc -std=c99 -pthread -Iinclude -o sample_tests examples/sample_tests.c
 * src/testcracks.c -lm cl /W4 /Iinclude examples\sample_tests.c
 * src\testcracks.c
 *
 * Run:
 *   ./sample_tests                                  # Run all
 *   ./sample_tests --suite "Math Tests"             # Run one suite
 *   ./sample_tests --test "Math Tests" "addition works"
 *   ./sample_tests --match "string"                 # Tests whose name contains
 * "string"
 *   ./sample_tests --parallel                       # Suites in parallel
 *   ./sample_tests --junit results.xml              # JUnit XML report
 *   ./sample_tests --slow 250                       # Mark tests slower than
 * 250 ms
 *   ./sample_tests --list                           # Machine-readable listing
 */

#include "testcracks.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <process.h>
#define sample_process_id() _getpid()
#define sample_make_directory(path) _mkdir(path)
#define sample_remove_directory(path) _rmdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define sample_process_id() getpid()
/* rwxr-xr-x without an octal literal, which C2y deprecates */
#define sample_make_directory(path)                                            \
  mkdir(path, S_IRWXU | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH)
#define sample_remove_directory(path) rmdir(path)
#endif

/* ============================================================
   MATH TESTS - Basic assertions
   ============================================================ */

static TestResult test_addition_works(void) {
  return tc_assert_equal_int(4, 2 + 2, "should equal 4");
}

static TestResult test_string_length(void) {
  return tc_assert_equal_size(5, strlen("hello"), "should be 5 chars");
}

static TestResult test_positive_numbers(void) {
  return tc_assert_true(5 > 0, "should be positive");
}

static const Test math_tests[] = {
    TC_TEST("addition works", test_addition_works),
    TC_TEST("string length", test_string_length),
    TC_TEST("positive numbers", test_positive_numbers),
};

/* ============================================================
   VALIDATION TESTS - Accumulate or short-circuit
   ============================================================ */

/* Every check runs; all failures are reported. */
static TestResult test_validate_order(void) {
  int total = 100;
  int item_count = 3;
  bool has_customer = true;
  TestResult result = tc_assert_true(total > 0, "total positive");

  result = tc_combine(result, tc_assert_true(item_count > 0, "has items"));
  result = tc_combine(result, tc_assert_true(has_customer, "has customer"));
  return result;
}

/* Stops at the first check that does not pass. */
static TestResult test_dependent_checks(void) {
  int value = 42;
  TestResult result = tc_assert_true(value > 0, "must be positive");

  if (!tc_is_pass(result))
    return result;
  result = tc_assert_true(value < 100, "must be under 100");
  if (!tc_is_pass(result))
    return result;
  return tc_assert_equal_int(42, value, "should be 42");
}

static const Test validation_tests[] = {
    TC_TEST("validate order (accumulate)", test_validate_order),
    TC_TEST("dependent checks (short-circuit)", test_dependent_checks),
};

/* ============================================================
   SKIP TESTS - Conditional execution
   ============================================================ */

static TestResult test_posix_only(void) {
#ifdef _WIN32
  bool is_posix = false;
#else
  bool is_posix = true;
#endif
  TestResult guard = tc_skip_unless(is_posix, "POSIX only test");

  if (!tc_is_pass(guard))
    return guard;
  return tc_assert_true(true, "posix-specific logic");
}

static TestResult test_windows_only(void) {
#ifdef _WIN32
  bool is_windows = true;
#else
  bool is_windows = false;
#endif
  TestResult guard = tc_skip_unless(is_windows, "Windows only test");

  if (!tc_is_pass(guard))
    return guard;
  return tc_assert_true(true, "windows-specific logic");
}

static TestResult test_skip_in_ci(void) {
  TestResult guard = tc_skip_if(getenv("CI") != NULL, "too slow for CI");

  if (!tc_is_pass(guard))
    return guard;
  return tc_assert_true(true, "slow test logic here");
}

static const Test skip_tests[] = {
    TC_TEST("posix only", test_posix_only),
    TC_TEST("windows only", test_windows_only),
    TC_TEST("skip in CI", test_skip_in_ci),
    TC_SKIP_TEST("not implemented", "waiting for feature X"),
};

/* ============================================================
   COLLECTION TESTS - Any element type
   ============================================================ */

static TestResult test_collection_contains(void) {
  static const int numbers[] = {1, 2, 3, 4, 5};
  int present = 3;
  int absent = 99;
  TcArray items = TC_ARRAY(numbers);
  TestResult result = tc_assert_not_empty(items, "should have elements");

  result = tc_combine(result, tc_assert_count(5, items, "should have 5"));
  result = tc_combine(
      result, tc_assert_contains(&present, items, tc_compare_int, "has 3"));
  result = tc_combine(
      result, tc_assert_not_contains(&absent, items, tc_compare_int, "no 99"));
  return result;
}

static TestResult test_collection_order_free(void) {
  static const int listed[] = {3, 1, 2, 2};
  static const int shuffled[] = {2, 3, 2, 1};
  static const int some[] = {1, 3};
  TestResult result =
      tc_assert_elements_match(TC_ARRAY(listed), TC_ARRAY(shuffled),
                               tc_compare_int, "same elements, any order");

  return tc_combine(result, tc_assert_subset(TC_ARRAY(some), TC_ARRAY(listed),
                                             tc_compare_int, "is a subset"));
}

static TestResult test_collection_strings(void) {
  static const char *const names[] = {"ada", "grace", "linus"};
  const char *wanted = "grace";

  return tc_assert_contains(&wanted, TC_ARRAY(names), tc_compare_string,
                            "has grace");
}

static TestResult test_empty_collection(void) {
  return tc_assert_empty(tc_array(NULL, 0, sizeof(int)), "should be empty");
}

static const Test collection_tests[] = {
    TC_TEST("contains and count", test_collection_contains),
    TC_TEST("order-free match and subset", test_collection_order_free),
    TC_TEST("strings", test_collection_strings),
    TC_TEST("empty collection", test_empty_collection),
};

/* ============================================================
   NUMERIC, STRING AND POINTER TESTS
   ============================================================ */

static TestResult test_numeric_comparisons(void) {
  TestResult result = tc_assert_greater_int(10, 5, "10 > 5");

  result = tc_combine(result, tc_assert_less_int(3, 7, "3 < 7"));
  result = tc_combine(result, tc_assert_greater_or_equal_int(5, 5, "5 >= 5"));
  result = tc_combine(result, tc_assert_less_or_equal_int(5, 5, "5 <= 5"));
  return result;
}

static TestResult test_floating_point(void) {
  return tc_assert_in_delta(3.14159, 22.0 / 7.0, 0.01, "close to pi");
}

static TestResult test_strings(void) {
  TestResult result = tc_assert_equal_str("hello", "hello", "strings match");

  return tc_combine(
      result, tc_assert_not_equal_str("hello", "world", "different strings"));
}

static TestResult test_pointers(void) {
  int value = 42;
  const char *missing = NULL;
  TestResult result = tc_assert_equal_ptr(&value, &value, "same pointer");

  result = tc_combine(
      result, tc_assert_not_equal_ptr(&value, NULL, "different pointers"));
  result = tc_combine(result, tc_assert_nil(missing, "should be null"));
  result = tc_combine(result, tc_assert_not_nil(&value, "should not be null"));
  return result;
}

static const Test value_tests[] = {
    TC_TEST("numeric comparisons", test_numeric_comparisons),
    TC_TEST("floating point delta", test_floating_point),
    TC_TEST("strings", test_strings),
    TC_TEST("pointers and nil", test_pointers),
};

/* ============================================================
   DATA-DRIVEN TESTS - One function, many cases
   ============================================================ */

typedef struct {
  int input;
  int expected;
} DoublingCase;

static const DoublingCase doubling_cases[] = {
    {2, 4}, {5, 10}, {10, 20}, {0, 0}, {-5, -10},
};

static TestResult test_doubles(TestContext context) {
  const DoublingCase *doubling_case = (const DoublingCase *)context.case_data;
  return tc_assert_equal_int(doubling_case->expected, doubling_case->input * 2,
                             "should double");
}

static const Test doubling_tests[] = {
    TC_TEST_CASE("2 * 2 = 4", test_doubles, &doubling_cases[0]),
    TC_TEST_CASE("5 * 2 = 10", test_doubles, &doubling_cases[1]),
    TC_TEST_CASE("10 * 2 = 20", test_doubles, &doubling_cases[2]),
    TC_TEST_CASE("0 * 2 = 0", test_doubles, &doubling_cases[3]),
    TC_TEST_CASE("-5 * 2 = -10", test_doubles, &doubling_cases[4]),
};

/* ============================================================
   FILE TESTS - Setup and teardown
   ============================================================ */

typedef struct {
  char directory[256];
  char file_path[512];
} FileEnvironment;

static FileEnvironment file_environment;

static SetupResult file_tests_setup(void) {
#ifdef _WIN32
  const char *temporary = getenv("TEMP") ? getenv("TEMP") : ".";
  const char *separator = "\\";
#else
  const char *temporary = "/tmp";
  const char *separator = "/";
#endif
  SetupResult failed = {-1, NULL};
  SetupResult ready = {0, &file_environment};

  snprintf(file_environment.directory, sizeof(file_environment.directory),
           "%s%stestcracks_%d", temporary, separator, (int)sample_process_id());
  if (sample_make_directory(file_environment.directory) != 0)
    return failed;
  snprintf(file_environment.file_path, sizeof(file_environment.file_path),
           "%s%stest.txt", file_environment.directory, separator);
  return ready;
}

static void file_tests_teardown(void *environment) {
  FileEnvironment *files = (FileEnvironment *)environment;
  remove(files->file_path);
  sample_remove_directory(files->directory);
}

static TestResult write_text(const char *path, const char *mode,
                             const char *text) {
  FILE *file = fopen(path, mode);
  if (file == NULL)
    return tc_fail_with("could not open file", path, "fopen failed");
  fputs(text, file);
  return fclose(file) == 0 ? tc_pass() : tc_fail("could not close file");
}

static TestResult read_text(const char *path, char *buffer, size_t capacity) {
  FILE *file = fopen(path, "r");
  size_t length;
  if (file == NULL)
    return tc_fail_with("could not open file", path, "fopen failed");
  length = fread(buffer, 1, capacity - 1, file);
  buffer[length] = '\0';
  fclose(file);
  return tc_pass();
}

static TestResult test_can_write_and_read(TestContext context) {
  FileEnvironment *files = (FileEnvironment *)context.environment;
  char content[64];
  TestResult result = write_text(files->file_path, "w", "hello");

  if (!tc_is_pass(result))
    return result;
  result = read_text(files->file_path, content, sizeof(content));
  if (!tc_is_pass(result))
    return result;
  return tc_assert_equal_str("hello", content, "should read content");
}

static TestResult test_can_append(TestContext context) {
  FileEnvironment *files = (FileEnvironment *)context.environment;
  char content[64];
  TestResult result = write_text(files->file_path, "w", "hello");

  if (tc_is_pass(result))
    result = write_text(files->file_path, "a", " world");
  if (tc_is_pass(result))
    result = read_text(files->file_path, content, sizeof(content));
  if (!tc_is_pass(result))
    return result;
  return tc_assert_equal_str("hello world", content, "should append");
}

static const Test file_tests[] = {
    TC_TEST_WITH("can write and read", test_can_write_and_read),
    TC_TEST_WITH("can append", test_can_append),
    TC_SKIP_TEST("performance test", "too slow for regular runs"),
};

/* ============================================================
   MAIN
   ============================================================ */

static const Suite all_suites[] = {
    TC_SUITE("Math Tests", math_tests),
    TC_SUITE("Validation Tests", validation_tests),
    TC_SUITE("Skip Tests", skip_tests),
    TC_SUITE("Collection Tests", collection_tests),
    TC_SUITE("Value Tests", value_tests),
    TC_SUITE("Data-Driven Tests", doubling_tests),
    TC_SUITE_WITH("File Operations", file_tests_setup, file_tests_teardown,
                  file_tests),
};

int main(int argc, char **argv) {
  SuiteList suites = TC_LIST(all_suites);
  return tc_main(argc, argv, suites);
}
