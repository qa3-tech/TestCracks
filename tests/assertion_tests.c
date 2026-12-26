/*
 * TestCracks self-tests: assertion messages and collection checks.
 */

#include "testcracks_tests.h"

#include <limits.h>
#include <string.h>

static TestResult test_double_message_shows_digits(void) {
  TestResult failure = tc_assert_equal_double(0.3, 0.1 + 0.2, "sum");
  return tc_assert_equal_str("0.30000000000000004", failure.errors[0].actual,
                             "enough digits to see the difference");
}

static TestResult test_not_equal_str_marks_cut(void) {
  char long_text[TC_MAX_VALUE_LENGTH * 2];
  TestResult failure;

  memset(long_text, 'a', sizeof(long_text) - 1);
  long_text[sizeof(long_text) - 1] = '\0';
  failure = tc_assert_not_equal_str(long_text, long_text, "same text");
  return assert_marked_cut(failure.errors[0].expected, TC_MAX_VALUE_LENGTH);
}

static TestResult test_collection_failures(void) {
  static const int numbers[] = {1, 2, 2};
  static const int other[] = {1, 1, 2};
  int absent = 9;
  int present = 2;
  TcArray items = TC_ARRAY(numbers);
  TestResult found;
  TestResult result;

  result = tc_assert_true(tc_is_fail(tc_assert_contains(&absent, items, tc_compare_int, "x")),
                          "missing element fails");
  /* A local keeps the result alive; C99 ends a call's result at the next
     sequence point. */
  found = tc_assert_not_contains(&present, items, tc_compare_int, "x");
  result = tc_combine(result,
                      tc_assert_equal_str("found at index 1", found.errors[0].actual, "reports the index"));
  result = tc_combine(result, tc_assert_true(tc_is_fail(tc_assert_elements_match(items, TC_ARRAY(other),
                                                                                 tc_compare_int, "x")),
                                             "different counts of an element fail"));
  return tc_combine(
      result, tc_assert_true(tc_is_fail(tc_assert_not_subset(TC_ARRAY(other), items, tc_compare_int, "x")),
                             "a subset fails not_subset"));
}

static TestResult test_invalid_array_fails(void) {
  int element = 1;
  return tc_assert_true(
      tc_is_fail(tc_assert_contains(&element, tc_array(NULL, 3, sizeof(int)), tc_compare_int, "x")),
      "NULL items with a count fails instead of crashing");
}

static TestResult assert_failure(TestResult failure, const char *expected, const char *actual) {
  TestResult result = tc_assert_true(tc_is_fail(failure), "check fails");
  if (!tc_is_pass(result))
    return result;
  result = tc_assert_equal_str(expected, failure.errors[0].expected, "expected text");
  return tc_combine(result, tc_assert_equal_str(actual, failure.errors[0].actual, "actual text"));
}

static TestResult test_int64_passes(void) {
  TestResult result = tc_assert_equal_int64(INT64_MIN, INT64_MIN, "equal");
  result = tc_combine(result, tc_assert_not_equal_int64(INT64_MIN, INT64_MAX, "not equal"));
  result = tc_combine(result, tc_assert_greater_int64(INT64_MAX, INT64_MIN, "greater"));
  result = tc_combine(result, tc_assert_greater_or_equal_int64(INT64_MAX, INT64_MAX, "greater or equal"));
  result = tc_combine(result, tc_assert_less_int64(INT64_MIN, INT64_MAX, "less"));
  return tc_combine(result, tc_assert_less_or_equal_int64(INT64_MIN, INT64_MIN, "less or equal"));
}

static TestResult test_int64_failures(void) {
  const char *minimum = "-9223372036854775808";
  const char *maximum = "9223372036854775807";
  /* 0 and 2^32 agree in their low 32 bits. */
  TestResult result = assert_failure(tc_assert_equal_int64(0, INT64_C(4294967296), "x"), "0", "4294967296");
  result = tc_combine(result, assert_failure(tc_assert_not_equal_int64(INT64_MIN, INT64_MIN, "x"),
                                             "not -9223372036854775808", minimum));
  result = tc_combine(result, assert_failure(tc_assert_greater_int64(INT64_MAX, INT64_MAX, "x"),
                                             "> 9223372036854775807", maximum));
  result = tc_combine(result, assert_failure(tc_assert_greater_or_equal_int64(INT64_MIN, INT64_MAX, "x"),
                                             ">= 9223372036854775807", minimum));
  result = tc_combine(result, assert_failure(tc_assert_less_int64(INT64_MIN, INT64_MIN, "x"),
                                             "< -9223372036854775808", minimum));
  return tc_combine(result, assert_failure(tc_assert_less_or_equal_int64(INT64_MAX, INT64_MIN, "x"),
                                           "<= -9223372036854775808", maximum));
}

static TestResult test_uint64_passes(void) {
  TestResult result = tc_assert_equal_uint64(UINT64_MAX, UINT64_MAX, "equal");
  result = tc_combine(result, tc_assert_not_equal_uint64(0, UINT64_MAX, "not equal"));
  /* Read as signed, UINT64_MAX is -1 and these orderings flip. */
  result = tc_combine(result, tc_assert_greater_uint64(UINT64_MAX, 1, "greater"));
  result = tc_combine(result, tc_assert_greater_or_equal_uint64(UINT64_MAX, UINT64_MAX, "greater or equal"));
  result = tc_combine(result, tc_assert_less_uint64(1, UINT64_MAX, "less"));
  return tc_combine(result, tc_assert_less_or_equal_uint64(UINT64_MAX, UINT64_MAX, "less or equal"));
}

static TestResult test_uint64_failures(void) {
  const char *maximum = "18446744073709551615";
  /* 0 and 2^32 agree in their low 32 bits. */
  TestResult result =
      assert_failure(tc_assert_equal_uint64(0, UINT64_C(4294967296), "x"), "0", "4294967296");
  result = tc_combine(result, assert_failure(tc_assert_not_equal_uint64(UINT64_MAX, UINT64_MAX, "x"),
                                             "not 18446744073709551615", maximum));
  result = tc_combine(result, assert_failure(tc_assert_greater_uint64(UINT64_MAX, UINT64_MAX, "x"),
                                             "> 18446744073709551615", maximum));
  result = tc_combine(result, assert_failure(tc_assert_greater_or_equal_uint64(1, UINT64_MAX, "x"),
                                             ">= 18446744073709551615", "1"));
  result = tc_combine(result, assert_failure(tc_assert_less_uint64(UINT64_MAX, UINT64_MAX, "x"),
                                             "< 18446744073709551615", maximum));
  return tc_combine(result,
                    assert_failure(tc_assert_less_or_equal_uint64(UINT64_MAX, 1, "x"), "<= 1", maximum));
}

/* first and second hold different values; first is the smaller. */
static TestResult assert_orders(TcCompare compare, const void *first, const void *second) {
  TestResult result = tc_assert_less_int(compare(first, second), 0, "smaller first");
  result = tc_combine(result, tc_assert_greater_int(compare(second, first), 0, "larger first"));
  return tc_combine(result, tc_assert_equal_int(0, compare(second, second), "same value"));
}

static TestResult test_wide_comparators(void) {
  static const unsigned int uint_values[] = {1, UINT_MAX};
  static const int64_t int64_values[] = {INT64_MIN, INT64_MAX};
  static const uint64_t uint64_values[] = {1, UINT64_MAX};
  TestResult result = assert_orders(tc_compare_uint, &uint_values[0], &uint_values[1]);
  result = tc_combine(result, assert_orders(tc_compare_int64, &int64_values[0], &int64_values[1]));
  result = tc_combine(result, assert_orders(tc_compare_uint64, &uint64_values[0], &uint64_values[1]));
  return tc_combine(result, tc_assert_contains(&uint64_values[1], TC_ARRAY(uint64_values), tc_compare_uint64,
                                               "finds UINT64_MAX"));
}

static const Test assertion_tests[] = {
    TC_TEST("double message shows digits", test_double_message_shows_digits),
    TC_TEST("not_equal_str marks the cut", test_not_equal_str_marks_cut),
    TC_TEST("collection failures", test_collection_failures),
    TC_TEST("invalid array fails", test_invalid_array_fails),
    TC_TEST("int64 passes at its limits", test_int64_passes),
    TC_TEST("int64 failures show the values", test_int64_failures),
    TC_TEST("uint64 passes at its limits", test_uint64_passes),
    TC_TEST("uint64 failures show the values", test_uint64_failures),
    TC_TEST("wide comparators order values", test_wide_comparators),
};

const Suite assertion_suite = TC_SUITE("Assertions", assertion_tests);
