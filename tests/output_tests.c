/*
 * TestCracks self-tests: console text, JUnit XML and the editor listing.
 */

#include "testcracks_tests.h"

static TestResult test_formats_durations(void) {
  char buffer[32];
  TestResult result;

  result = tc_assert_equal_str("0.50 ms", tc_format_duration(0.5, buffer, 32),
                               "under 1 ms");
  result = tc_combine(
      result, tc_assert_equal_str("12 ms", tc_format_duration(12.4, buffer, 32),
                                  "milliseconds"));
  return tc_combine(
      result, tc_assert_equal_str(
                  "1.50 s", tc_format_duration(1500.0, buffer, 32), "seconds"));
}

static TestResult test_prints_suite_and_summary(void) {
  static const Test tests[] = {TC_TEST("breaks", failing_test)};
  static const Suite suite = TC_SUITE("Math", tests);
  TestOutcome outcome;
  SuiteOutcome suite_outcome;
  TcSlowThreshold slow = {true, 1.0};
  char output[CAPTURE_CAPACITY];
  FILE *stream = tmpfile();
  TestResult result;

  if (stream == NULL)
    return tc_fail("tmpfile failed");
  outcome.test = &tests[0];
  outcome.result = tc_fail_with("sum", "4", "5");
  outcome.elapsed_ms = 2.0;
  suite_outcome.suite = &suite;
  suite_outcome.outcomes = &outcome;
  suite_outcome.outcome_count = 1;
  suite_outcome.elapsed_ms = 3.0;
  suite_outcome.setup_status = 0;
  tc_print_suite_outcome(stream, &suite_outcome, false, slow);
  tc_print_summary(stream, tc_summarize(&suite_outcome, 1), 1, slow);
  read_stream(stream, output, sizeof(output));
  fclose(stream);
  result = assert_contains_text(output, "=== Math (3 ms) ===", "header");
  result = tc_combine(
      result, assert_contains_text(output,
                                   "breaks (2 ms [slow])\n  sum\n    Expected: "
                                   "4\n    Actual:   5\n",
                                   "failure detail"));
  return tc_combine(
      result, assert_contains_text(output,
                                   "0/1 passed, 1 failed, 0 skipped, 0 errored "
                                   "(Total: 3 ms), 1 slow (> 1 ms)",
                                   "summary"));
}

static TestResult test_junit_escapes(void) {
  static const Test tests[] = {TC_TEST("a<b>", passing_test),
                               TC_TEST("breaks", failing_test)};
  static const Suite suite = TC_SUITE("Math & More", tests);
  TestOutcome outcomes[2];
  SuiteOutcome suite_outcome;
  char output[CAPTURE_CAPACITY];
  FILE *stream = tmpfile();
  TestResult result;

  if (stream == NULL)
    return tc_fail("tmpfile failed");
  outcomes[0].test = &tests[0];
  outcomes[0].result = tc_pass();
  outcomes[0].elapsed_ms = 1.0;
  outcomes[1].test = &tests[1];
  outcomes[1].result = tc_fail_with("bad\x1b[31m", "4", "5");
  outcomes[1].elapsed_ms = 2.0;
  suite_outcome.suite = &suite;
  suite_outcome.outcomes = outcomes;
  suite_outcome.outcome_count = 2;
  suite_outcome.elapsed_ms = 3.0;
  suite_outcome.setup_status = 0;
  result = tc_assert_equal_int(0, tc_write_junit(stream, &suite_outcome, 1),
                               "writes");
  read_stream(stream, output, sizeof(output));
  fclose(stream);
  result = tc_combine(result, assert_contains_text(
                                  output, "<testsuite name=\"Math &amp; More\"",
                                  "escapes suite"));
  result = tc_combine(
      result, assert_contains_text(output, "a&lt;b&gt;", "escapes test"));
  return tc_combine(result, assert_contains_text(output, "bad\xef\xbf\xbd[31m",
                                                 "control character replaced"));
}

static TestResult test_list_escapes_and_flags_duplicates(void) {
  static const Test tests[] = {TC_TEST("adds", passing_test),
                               TC_TEST("tab\there", passing_test),
                               TC_TEST("adds", passing_test)};
  static const Suite suites_array[] = {TC_SUITE("Math", tests)};
  SuiteList suites = TC_LIST(suites_array);
  char output[CAPTURE_CAPACITY];
  FILE *stream = tmpfile();
  TestResult result;

  if (stream == NULL)
    return tc_fail("tmpfile failed");
  tc_print_list(stream, suites);
  read_stream(stream, output, sizeof(output));
  fclose(stream);
  result = assert_contains_text(output, "testcracks-list 1\nsuite\tMath\t",
                                "header and suite");
  result = tc_combine(
      result, assert_contains_text(output, "tab\\there", "escapes tab"));
  return tc_combine(
      result,
      assert_contains_text(output, "error\tMath\tduplicate test name: adds",
                           "flags duplicate"));
}

static const Test output_tests[] = {
    TC_TEST("formats durations", test_formats_durations),
    TC_TEST("prints suite and summary", test_prints_suite_and_summary),
    TC_TEST("JUnit escapes", test_junit_escapes),
    TC_TEST("list escapes and flags duplicates",
            test_list_escapes_and_flags_duplicates),
};

const Suite output_suite = TC_SUITE("Output", output_tests);
