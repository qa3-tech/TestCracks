/*
 * TestCracks self-tests: TestCracks checking its own pure functions.
 * Each suite lives in its own file in tests/; this file runs them all.
 *
 * Build and run (compile every .c file in tests/):
 *   cc -std=c99 -pthread -Iinclude -o testcracks_tests \
 *      tests/[a-z]*.c src/testcracks.c -lm
 *   ./testcracks_tests
 */

#include "testcracks_tests.h"

int main(int argc, char **argv) {
  const Suite all_suites[] = {composition_suite, argument_suite, runner_suite,
                              output_suite, assertion_suite};
  SuiteList suites = TC_LIST(all_suites);
  return tc_main(argc, argv, suites);
}
