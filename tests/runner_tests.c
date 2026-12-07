/*
 * TestCracks self-tests: running suites, setup and teardown, timing.
 */

#include "testcracks_tests.h"

/* Written only by sequential inner runs; see runner_parallel_suites. */
static double clock_ticks;
static int setup_calls;
static int teardown_calls;

static double ticking_clock(void) {
  clock_ticks += 10.0;
  return clock_ticks;
}

static SetupResult counting_setup(void) {
  SetupResult ready = {0, NULL};
  setup_calls++;
  return ready;
}

static SetupResult failing_setup(void) {
  SetupResult failed = {7, NULL};
  setup_calls++;
  return failed;
}

static void counting_teardown(void *environment) {
  (void)environment;
  teardown_calls++;
}

/* Pure setups for parallel runs: they write nothing shared. */
static SetupResult quiet_setup(void) {
  SetupResult ready = {0, NULL};
  return ready;
}

static SetupResult quiet_failing_setup(void) {
  SetupResult failed = {7, NULL};
  return failed;
}

/* Setup hands out this address; the test below checks it arrives. */
static int environment_marker;

static SetupResult marker_setup(void) {
  SetupResult ready = {0, &environment_marker};
  return ready;
}

static TestResult reads_marker(TestContext context) {
  return tc_assert_equal_ptr(&environment_marker, context.environment,
                             "environment from setup");
}

static const Test runner_inner_tests[] = {
    TC_TEST("adds", passing_test),
    TC_TEST("breaks", failing_test),
    TC_SKIP_TEST("later", "not ready"),
    {"no function", NULL, NULL, NULL, NULL, NULL, 0},
};

/* Written by hand: the TC_TEST macros never set both functions. */
static const Test both_functions_tests[] = {
    {"both", passing_test, reads_marker, NULL, NULL, NULL, 0},
};

static const Suite both_functions_suites[] = {
    TC_SUITE("Both", both_functions_tests),
};

static const Test marker_tests[] = {
    TC_TEST_WITH("reads marker", reads_marker),
};

static const Suite marker_suites[] = {
    TC_SUITE_WITH("Marker", marker_setup, NULL, marker_tests),
};

static const Suite runner_inner_suites[] = {
    TC_SUITE_WITH("Inner", counting_setup, counting_teardown,
                  runner_inner_tests),
    TC_SUITE_WITH("Broken setup", failing_setup, counting_teardown,
                  runner_inner_tests),
};

static const Suite runner_parallel_suites[] = {
    TC_SUITE_WITH("Inner", quiet_setup, NULL, runner_inner_tests),
    TC_SUITE_WITH("Broken setup", quiet_failing_setup, NULL,
                  runner_inner_tests),
};

static TestResult test_runs_and_counts(void) {
  SuiteList suites = TC_LIST(runner_inner_suites);
  TestOutcome test_outcomes[8];
  SuiteOutcome suite_outcomes[2];
  TcFilter all = {TC_FILTER_ALL, NULL, NULL, NULL};
  RunSummary summary;
  TestResult result;

  setup_calls = 0;
  teardown_calls = 0;
  tc_run_suites(suites, all, tc_system_clock, false, test_outcomes, 8,
                suite_outcomes, 2);
  summary = tc_summarize(suite_outcomes, 2);
  result = tc_assert_equal_size(1, summary.passed, "passed");
  result = tc_combine(result, tc_assert_equal_size(2, summary.failed,
                                                   "failed, missing run counts"));
  result = tc_combine(result, tc_assert_equal_size(1, summary.skipped, "skip"));
  result = tc_combine(result, tc_assert_equal_size(4, summary.errored,
                                                   "setup failure errors all"));
  result = tc_combine(result, tc_assert_equal_int(2, setup_calls, "setups"));
  return tc_combine(result, tc_assert_equal_int(1, teardown_calls,
                                                "no teardown after failed setup"));
}

static TestResult test_unselected_suite_skips_setup(void) {
  SuiteList suites = TC_LIST(runner_inner_suites);
  TestOutcome test_outcomes[8];
  SuiteOutcome suite_outcomes[2];
  TcFilter only_inner = {TC_FILTER_SUITE, "Inner", NULL, NULL};
  TestResult result;

  setup_calls = 0;
  tc_run_suites(suites, only_inner, tc_system_clock, false, test_outcomes, 8,
                suite_outcomes, 2);
  result = tc_assert_equal_int(1, setup_calls, "one setup");
  return tc_combine(result, tc_assert_equal_size(0,
                                                 suite_outcomes[1].outcome_count,
                                                 "other suite left out"));
}

static TestResult test_durations_use_injected_clock(void) {
  SuiteList suites = TC_LIST(runner_inner_suites);
  TestOutcome test_outcomes[8];
  SuiteOutcome suite_outcomes[2];
  TcFilter one_test = {TC_FILTER_TEST, "Inner", "adds", NULL};
  TestResult result;

  clock_ticks = 0.0;
  tc_run_suites(suites, one_test, ticking_clock, false, test_outcomes, 8,
                suite_outcomes, 2);
  /* suite start, test start, test end, suite end: each read adds 10 ms */
  result = tc_assert_equal_double(10.0, suite_outcomes[0].outcomes[0].elapsed_ms,
                                  "test duration");
  return tc_combine(result, tc_assert_equal_double(30.0,
                                                   suite_outcomes[0].elapsed_ms,
                                                   "suite duration"));
}

static TestResult test_parallel_matches_sequential(void) {
  SuiteList suites = TC_LIST(runner_parallel_suites);
  TestOutcome sequential_tests[8];
  TestOutcome parallel_tests[8];
  SuiteOutcome sequential_suites[2];
  SuiteOutcome parallel_suites[2];
  TcFilter all = {TC_FILTER_ALL, NULL, NULL, NULL};
  RunSummary sequential;
  RunSummary parallel;
  TestResult result;

  tc_run_suites(suites, all, tc_system_clock, false, sequential_tests, 8,
                sequential_suites, 2);
  tc_run_suites(suites, all, tc_system_clock, true, parallel_tests, 8,
                parallel_suites, 2);
  sequential = tc_summarize(sequential_suites, 2);
  parallel = tc_summarize(parallel_suites, 2);
  result = tc_assert_equal_size(sequential.passed, parallel.passed, "passed");
  result = tc_combine(result, tc_assert_equal_size(sequential.failed,
                                                   parallel.failed, "failed"));
  result = tc_combine(result, tc_assert_equal_size(sequential.errored,
                                                   parallel.errored, "errored"));
  return tc_combine(result, tc_assert_equal_str("Broken setup",
                                                parallel_suites[1].suite->name,
                                                "suite order kept"));
}

static TestResult test_setup_environment_reaches_tests(void) {
  SuiteList suites = TC_LIST(marker_suites);
  TestOutcome test_outcomes[1];
  SuiteOutcome suite_outcomes[1];
  TcFilter all = {TC_FILTER_ALL, NULL, NULL, NULL};

  tc_run_suites(suites, all, tc_system_clock, false, test_outcomes, 1,
                suite_outcomes, 1);
  return tc_assert_equal_size(1, tc_summarize(suite_outcomes, 1).passed,
                              "test saw the environment");
}

static TestResult test_both_functions_fail(void) {
  SuiteList suites = TC_LIST(both_functions_suites);
  TestOutcome test_outcomes[1];
  SuiteOutcome suite_outcomes[1];
  TcFilter all = {TC_FILTER_ALL, NULL, NULL, NULL};
  TestResult result;

  tc_run_suites(suites, all, tc_system_clock, false, test_outcomes, 1,
                suite_outcomes, 1);
  result = tc_assert_true(tc_is_fail(test_outcomes[0].result),
                          "a test with both functions fails");
  if (!tc_is_pass(result))
    return result;
  return tc_assert_equal_str("test sets both check and with_context",
                             test_outcomes[0].result.errors[0].message,
                             "names the problem");
}

static TestResult test_small_buffers_are_refused(void) {
  SuiteList suites = TC_LIST(runner_inner_suites);
  TestOutcome test_outcomes[2];
  SuiteOutcome suite_outcomes[2];
  TcFilter all = {TC_FILTER_ALL, NULL, NULL, NULL};

  return tc_assert_false(tc_run_suites(suites, all, tc_system_clock, false,
                                       test_outcomes, 2, suite_outcomes, 2),
                         "refuses a test buffer that is too small");
}

/* Runner tests share the counters above, so they stay in one suite (one
   thread). Inner parallel runs use runner_parallel_suites, which never
   touch them. */
static const Test runner_tests[] = {
    TC_TEST("runs and counts", test_runs_and_counts),
    TC_TEST("unselected suite skips setup", test_unselected_suite_skips_setup),
    TC_TEST("durations use the injected clock",
            test_durations_use_injected_clock),
    TC_TEST("parallel matches sequential", test_parallel_matches_sequential),
    TC_TEST("setup environment reaches tests",
            test_setup_environment_reaches_tests),
    TC_TEST("test with both functions fails", test_both_functions_fail),
    TC_TEST("small buffers are refused", test_small_buffers_are_refused),
};

const Suite runner_suite = TC_SUITE("Runner", runner_tests);