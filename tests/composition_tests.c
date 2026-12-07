/*
 * TestCracks self-tests: combining results, error overflow and truncation.
 */

#include "testcracks_tests.h"

#include <string.h>

static TestResult test_fail_outranks_skip(void) {
  TestResult fail_then_skip = tc_combine(tc_fail("boom"), tc_skip("later"));
  TestResult skip_then_fail = tc_combine(tc_skip("later"), tc_fail("boom"));
  TestResult result;

  result = tc_assert_true(tc_is_fail(fail_then_skip), "fail + skip is fail");
  result = tc_combine(result, tc_assert_true(tc_is_fail(skip_then_fail),
                                             "skip + fail is fail"));
  return tc_combine(
      result, tc_assert_equal_str("boom", skip_then_fail.errors[0].message,
                                  "keeps the failure message"));
}

static TestResult test_skip_outranks_pass(void) {
  return tc_assert_true(tc_is_skip(tc_combine(tc_pass(), tc_skip("later"))),
                        "pass + skip is skip");
}

static TestResult test_failures_merge(void) {
  TestResult merged = tc_combine(tc_fail("first"), tc_fail("second"));
  TestResult result;

  result = tc_assert_equal_int(2, merged.error_count, "both errors kept");
  return tc_combine(
      result,
      tc_assert_equal_str("second", merged.errors[1].message, "order kept"));
}

static TestResult test_overflow_is_counted(void) {
  TestResult merged = tc_fail("error");
  int index;
  TestResult result;

  for (index = 1; index < TC_MAX_ERRORS + 3; index++)
    merged = tc_combine(merged, tc_fail("error"));
  result = tc_assert_equal_int(TC_MAX_ERRORS, merged.error_count, "kept");
  return tc_combine(result, tc_assert_equal_int(3, merged.dropped_error_count,
                                                "dropped are counted"));
}

static TestResult test_long_text_shows_truncation(void) {
  char long_message[TC_MAX_MESSAGE_LENGTH * 2];
  TestResult failure;

  memset(long_message, 'a', sizeof(long_message) - 1);
  long_message[sizeof(long_message) - 1] = '\0';
  failure = tc_fail(long_message);
  return assert_marked_cut(failure.errors[0].message, TC_MAX_MESSAGE_LENGTH);
}

static TestResult test_truncation_keeps_utf8_whole(void) {
  char accents[TC_MAX_MESSAGE_LENGTH * 2];
  size_t index;
  TestResult failure;
  size_t length;

  for (index = 0; index + 2 < sizeof(accents); index += 2)
    memcpy(accents + index, "\xc3\xa9", 2); /* é */
  accents[index] = '\0';
  failure = tc_fail(accents);
  length = strlen(failure.errors[0].message);
  /* "..." follows a complete two-byte character: even byte count before it. */
  return tc_assert_equal_size(0, (length - 3) % 2, "no split character");
}

static const Test composition_tests[] = {
    TC_TEST("fail outranks skip", test_fail_outranks_skip),
    TC_TEST("skip outranks pass", test_skip_outranks_pass),
    TC_TEST("failures merge", test_failures_merge),
    TC_TEST("overflow is counted", test_overflow_is_counted),
    TC_TEST("long text shows truncation", test_long_text_shows_truncation),
    TC_TEST("truncation keeps UTF-8 whole", test_truncation_keeps_utf8_whole),
};

const Suite composition_suite = TC_SUITE("Composition", composition_tests);
