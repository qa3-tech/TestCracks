/*
 * TestCracks self-tests: helpers shared by the suites.
 */

#include "testcracks_tests.h"

#include <string.h>

/* Reads everything written to a temporary stream into buffer. */
bool read_stream(FILE *stream, char *buffer, size_t capacity) {
  size_t length;
  if (fflush(stream) != 0 || fseek(stream, 0, SEEK_SET) != 0)
    return false;
  length = fread(buffer, 1, capacity - 1, stream);
  buffer[length] = '\0';
  return true;
}

TestResult assert_contains_text(const char *haystack, const char *needle,
                                const char *message) {
  return strstr(haystack, needle) != NULL
             ? tc_pass()
             : tc_fail_with(message, needle, "not found in output");
}

/* Passes when ASCII text cut to fit capacity bytes fills them and ends
   with "...". */
TestResult assert_marked_cut(const char *text, size_t capacity) {
  size_t length = strlen(text);
  TestResult result =
      tc_assert_equal_size(capacity - 1, length, "cut text fills the buffer");
  if (!tc_is_pass(result))
    return result;
  return tc_assert_equal_str("...", text + length - 3,
                             "cut text ends with ...");
}

TestResult passing_test(void) { return tc_pass(); }

TestResult failing_test(void) { return tc_fail_with("sum", "4", "5"); }
