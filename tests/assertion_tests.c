/*
 * TestCracks self-tests: assertion messages and collection checks.
 */

#include "testcracks_tests.h"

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

  result = tc_assert_true(
      tc_is_fail(tc_assert_contains(&absent, items, tc_compare_int, "x")),
      "missing element fails");
  /* A local keeps the result alive; C99 ends a call's result at the next
     sequence point. */
  found = tc_assert_not_contains(&present, items, tc_compare_int, "x");
  result = tc_combine(result, tc_assert_equal_str("found at index 1",
                                                  found.errors[0].actual,
                                                  "reports the index"));
  result = tc_combine(
      result, tc_assert_true(tc_is_fail(tc_assert_elements_match(
                                 items, TC_ARRAY(other), tc_compare_int, "x")),
                             "different counts of an element fail"));
  return tc_combine(
      result, tc_assert_true(tc_is_fail(tc_assert_not_subset(
                                 TC_ARRAY(other), items, tc_compare_int, "x")),
                             "a subset fails not_subset"));
}

static TestResult test_invalid_array_fails(void) {
  int element = 1;
  return tc_assert_true(
      tc_is_fail(tc_assert_contains(&element, tc_array(NULL, 3, sizeof(int)),
                                    tc_compare_int, "x")),
      "NULL items with a count fails instead of crashing");
}

static const Test assertion_tests[] = {
    TC_TEST("double message shows digits", test_double_message_shows_digits),
    TC_TEST("not_equal_str marks the cut", test_not_equal_str_marks_cut),
    TC_TEST("collection failures", test_collection_failures),
    TC_TEST("invalid array fails", test_invalid_array_fails),
};

const Suite assertion_suite = TC_SUITE("Assertions", assertion_tests);
