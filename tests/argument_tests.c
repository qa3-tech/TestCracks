/*
 * TestCracks self-tests: argument parsing and filters.
 */

#include "testcracks_tests.h"

#include <string.h>

static TcCommand parse(int count, const char *const *words) {
  char *arguments[8];
  int index;
  for (index = 0; index < count && index < 8; index++)
    arguments[index] = (char *)words[index];
  return tc_parse_args(count, arguments);
}

static TestResult test_parses_run_options(void) {
  static const char *const words[] = {
      "--parallel", "--suite", "Math", "--junit", "out.xml", "--slow", "250"};
  TcCommand command = parse(7, words);
  TestResult result;

  result = tc_assert_true(command.kind == TC_COMMAND_RUN, "run");
  result = tc_combine(result, tc_assert_true(command.parallel, "parallel"));
  result =
      tc_combine(result, tc_assert_true(command.filter.kind == TC_FILTER_SUITE,
                                        "suite filter"));
  result =
      tc_combine(result, tc_assert_equal_str("Math", command.filter.suite_name,
                                             "suite name"));
  result = tc_combine(
      result, tc_assert_equal_str("out.xml", command.junit_file, "junit"));
  return tc_combine(result,
                    tc_assert_equal_double(250.0, command.slow.milliseconds,
                                           "slow threshold"));
}

static TestResult test_parses_commands(void) {
  static const char *const help[] = {"-h"};
  static const char *const list[] = {"--parallel", "--list"};
  static const char *const test_filter[] = {"--test", "Math", "adds"};
  static const char *const xml_alias[] = {"--xml", "r.xml"};
  TestResult result;

  result = tc_assert_true(parse(0, help).kind == TC_COMMAND_RUN, "no args");
  result = tc_combine(
      result, tc_assert_true(parse(1, help).kind == TC_COMMAND_HELP, "-h"));
  result =
      tc_combine(result, tc_assert_true(parse(2, list).kind == TC_COMMAND_LIST,
                                        "--list wins"));
  result =
      tc_combine(result, tc_assert_true(parse(3, test_filter).filter.kind ==
                                            TC_FILTER_TEST,
                                        "--test"));
  return tc_combine(result,
                    tc_assert_equal_str("r.xml", parse(2, xml_alias).junit_file,
                                        "--xml alias"));
}

static TestResult test_rejects_bad_arguments(void) {
  static const char *const slow_word[] = {"--slow", "fast"};
  static const char *const slow_negative[] = {"--slow", "-1"};
  static const char *const missing[] = {"--suite"};
  static const char *const unknown[] = {"--bogus"};
  TcCommand slow_command = parse(2, slow_word);
  TestResult result;

  result = tc_assert_true(slow_command.kind == TC_COMMAND_INVALID, "word");
  result = tc_combine(result, assert_contains_text(slow_command.error, "fast",
                                                   "names the value"));
  result = tc_combine(
      result, tc_assert_true(parse(2, slow_negative).kind == TC_COMMAND_INVALID,
                             "negative"));
  result = tc_combine(
      result, tc_assert_true(parse(1, missing).kind == TC_COMMAND_INVALID,
                             "missing value"));
  return tc_combine(
      result,
      tc_assert_true(parse(1, unknown).kind == TC_COMMAND_INVALID, "unknown"));
}

static TestResult test_long_argument_error_marks_cut(void) {
  char long_word[TC_MAX_MESSAGE_LENGTH * 2];
  const char *words[1];
  TcCommand command;

  memset(long_word, 'a', sizeof(long_word) - 1);
  long_word[sizeof(long_word) - 1] = '\0';
  words[0] = long_word;
  command = parse(1, words);
  return assert_marked_cut(command.error, TC_MAX_MESSAGE_LENGTH);
}

static TestResult test_filters(void) {
  TcFilter suite_filter = {TC_FILTER_SUITE, "Math", NULL, NULL};
  TcFilter test_filter = {TC_FILTER_TEST, "Math", "adds", NULL};
  TcFilter match_filter = {TC_FILTER_MATCH, NULL, NULL, "add"};
  TestResult result;

  result = tc_assert_true(tc_is_selected(suite_filter, "Math", "x"), "suite");
  result = tc_combine(result,
                      tc_assert_false(tc_is_selected(suite_filter, "Mat", "x"),
                                      "suite name is exact"));
  result = tc_combine(
      result,
      tc_assert_true(tc_is_selected(test_filter, "Math", "adds"), "test"));
  result = tc_combine(
      result, tc_assert_false(tc_is_selected(test_filter, "Math", "adds2"),
                              "test name is exact"));
  return tc_combine(
      result, tc_assert_true(tc_is_selected(match_filter, "Any", "it adds"),
                             "match is a substring"));
}

static const Test argument_tests[] = {
    TC_TEST("parses run options", test_parses_run_options),
    TC_TEST("parses commands", test_parses_commands),
    TC_TEST("rejects bad arguments", test_rejects_bad_arguments),
    TC_TEST("long argument error marks the cut",
            test_long_argument_error_marks_cut),
    TC_TEST("filters", test_filters),
};

const Suite argument_suite = TC_SUITE("Arguments", argument_tests);
