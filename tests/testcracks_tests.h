/*
 * TestCracks self-tests: shared helpers and the suites main() runs.
 */

#ifndef TESTCRACKS_TESTS_H
#define TESTCRACKS_TESTS_H

#include "testcracks.h"

#define CAPTURE_CAPACITY 16384

/* helpers.c */
bool read_stream(FILE *stream, char *buffer, size_t capacity);
TestResult assert_contains_text(const char *haystack, const char *needle,
                                const char *message);
TestResult assert_marked_cut(const char *text, size_t capacity);
TestResult passing_test(void);
TestResult failing_test(void);

/* One suite per file. */
extern const Suite composition_suite; /* composition_tests.c */
extern const Suite argument_suite;    /* argument_tests.c */
extern const Suite runner_suite;      /* runner_tests.c */
extern const Suite output_suite;      /* output_tests.c */
extern const Suite assertion_suite;   /* assertion_tests.c */

#endif /* TESTCRACKS_TESTS_H */
