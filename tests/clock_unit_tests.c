/*
  +----------------------------------------------------------------------+
  | Copyright 2026 Adrián Morelos                                        |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file clock_unit_tests.c
 * @brief The tests of the time now and of the stopwatch.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <test.h>
#include <test_arrays.h>
#include "../include/datetime.h"
#include "../include/datetime_clock.h"
#include "../include/datetime_logger.h"
#include "clock_unit_tests.h"
#include "clock_wrapper.h"
#include "test_dates.h"

/**
 * A time of the clock, and its text.
 */
struct now_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The seconds since 1970-01-01T00:00 in UTC.
   *
   * @var long long seconds.
   */
  long long seconds;

  /**
   * The text; NULL when the time is refused.
   *
   * @var const char *text.
   */
  const char *text;
};

/**
 * Times that are known from elsewhere: Python's calendar.timegm() gives their seconds.
 */
static const struct now_test now_tests[] = {
  {"the first second of 1970", 0, "1970-01-01 00:00:00"},
  {"each number is in its own place", 1798727405, "2026-12-31 14:30:05"},
  {"the last second before a leap day", 951782399, "2000-02-28 23:59:59"},
  {"the first second of a leap day", 951782400, "2000-02-29 00:00:00"},
  {"seconds that no int of 32 bits holds", 4294967296, "2106-02-07 06:28:16"},
  {"the last second before 1970", -1, "1969-12-31 23:59:59"},
  {"a whole minute before 1970", -60, "1969-12-31 23:59:00"},
  {"the last second of all", 253402300799, "9999-12-31 23:59:59"},
  {"the second after the last one", 253402300800, NULL},
  {"the first second of all", -62167219200, "0000-01-01 00:00:00"},
  {"the second before the first one", -62167219201, NULL},
};

/**
 * Set the clock, and write the time.
 *
 * @param const struct now_test *test
 *   The time and its text.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_known_time(const struct now_test *test) {
  const struct clock_plan plan = {.is_planned = true, .time = {.tv_sec = (time_t)test->seconds, .tv_nsec = 999999999}};
  clock_wrapper_plan(&plan);
  char text[ROOM_SIZE];
  unit_test_mark_bytes(text, sizeof(text));
  enum datetime_status status = datetime_write_now(text, DATETIME_NOW_SIZE);
  if (test->text == NULL) {
    size_t change_count = unit_test_count_changed_bytes(text, sizeof(text));
    return unit_test_report("datetime_write_now()", test->name, status == DATETIME_TOO_LARGE && change_count == 0);
  }
  size_t change_count = unit_test_count_changed_bytes(text + DATETIME_NOW_SIZE, (ROOM_SIZE - DATETIME_NOW_SIZE) * 1);
  bool is_right = (status == DATETIME_OK && memcmp(text, test->text, DATETIME_NOW_SIZE) == 0);
  return unit_test_report("datetime_write_now()", test->name, is_right && change_count == 0);
}

/**
 * Ask in a wrong way, and ask a clock that can't be read.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_now(void) {
  const struct clock_plan broken = {.is_planned = true, .is_broken = true};
  clock_wrapper_plan(&broken);
  char text[ROOM_SIZE];
  unit_test_mark_bytes(text, sizeof(text));
  enum datetime_status status = datetime_write_now(text, sizeof(text));
  size_t change_count = unit_test_count_changed_bytes(text, sizeof(text));
  size_t failure_count = unit_test_report("datetime_write_now()", "a clock that can't be read", status == DATETIME_READ_FAILED && change_count == 0);
  status = datetime_write_now(text, DATETIME_NOW_SIZE - 1);
  change_count = unit_test_count_changed_bytes(text, sizeof(text));
  failure_count += unit_test_report("datetime_write_now()", "a buffer without room for the zero byte", status == DATETIME_BAD_ARGUMENT && change_count == 0);
  status = datetime_write_now(NULL, DATETIME_NOW_SIZE);
  return failure_count + unit_test_report("datetime_write_now()", "a NULL buffer", status == DATETIME_BAD_ARGUMENT);
}

/**
 * Write the time of the real clock, and compare it with what the system says before and after.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_real_time(void) {
  const struct clock_plan none = {.is_planned = false};
  clock_wrapper_plan(&none);
  char text[DATETIME_NOW_SIZE] = "?";
  time_t before = time(NULL);
  enum datetime_status status = datetime_write_now(text, sizeof(text));
  time_t after = time(NULL);

  // With a T in place of the space, the first 16 characters are a date and time of the library.
  text[10] = 'T';
  double days = UNTOUCHED_DAYS;
  enum datetime_status days_status = datetime_text_to_days(text, TEXT_LENGTH, &days);
  double seconds = days * 86400.0 + strtod(&text[TEXT_LENGTH + 1], NULL);

  // time() can be some milliseconds late, and the days are rounded.
  bool is_right = (seconds > (double)before - 2.0 && seconds < (double)after + 2.0);
  return unit_test_report("datetime_write_now()", "the time of the real clock", status == DATETIME_OK && days_status == DATETIME_OK && is_right);
}

/**
 * Hand over the time as a logger asks for it: with a function of this type.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_log_time(void) {
  bool (*write_time)(char *text_out, size_t size) = datetime_write_log_time;
  const struct clock_plan plan = {.is_planned = true, .time = {.tv_sec = 1798727405}};
  clock_wrapper_plan(&plan);
  char text[DATETIME_NOW_SIZE] = "?";
  bool is_written = write_time(text, sizeof(text));
  bool is_right = is_written && strcmp(text, "2026-12-31 14:30:05") == 0;
  size_t failure_count = unit_test_report("datetime_write_log_time()", "the time of a log is there", is_right);
  const struct clock_plan broken = {.is_planned = true, .is_broken = true};
  clock_wrapper_plan(&broken);
  char untouched[DATETIME_NOW_SIZE] = "?";
  is_written = write_time(untouched, sizeof(untouched));
  is_right = !is_written && strcmp(untouched, "?") == 0;
  return failure_count + unit_test_report("datetime_write_log_time()", "a clock that can't be read has no time", is_right);
}

/**
 * Set the clocks.
 *
 * @param time_t seconds
 *   The whole seconds.
 * @param long nanoseconds
 *   The nanoseconds behind them.
 */
static void set_clocks(time_t seconds, long nanoseconds) {
  const struct clock_plan plan = {.is_planned = true, .time = {.tv_sec = seconds, .tv_nsec = nanoseconds}};
  clock_wrapper_plan(&plan);
}

/**
 * Measure times that are known, with clocks that the test sets.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_known_seconds(void) {
  set_clocks(100, 750000000);
  struct datetime_stopwatch stopwatch = datetime_start_stopwatch();
  double seconds = datetime_elapsed_seconds(&stopwatch);
  size_t failure_count = unit_test_report("datetime_elapsed_seconds()", "no time", seconds == 0.0);
  set_clocks(103, 0);
  seconds = datetime_elapsed_seconds(&stopwatch);
  failure_count += unit_test_report("datetime_elapsed_seconds()", "fewer nanoseconds than at the start", seconds == 2.25);
  struct datetime_stopwatch copy = stopwatch;
  set_clocks(1000000100, 875000000);
  seconds = datetime_elapsed_seconds(&stopwatch);
  failure_count += unit_test_report("datetime_elapsed_seconds()", "30 years, and it still goes on", seconds == 1000000000.125);
  seconds = datetime_elapsed_seconds(&copy);
  return failure_count + unit_test_report("datetime_elapsed_seconds()", "a copy of the stopwatch", seconds == 1000000000.125);
}

/**
 * Ask a stopwatch that can't tell the time.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_no_seconds(void) {
  double seconds = datetime_elapsed_seconds(NULL);
  bool has_none = isnan(seconds);
  size_t failure_count = unit_test_report("datetime_elapsed_seconds()", "a NULL stopwatch", has_none);
  const struct datetime_stopwatch nothing = {0};
  seconds = datetime_elapsed_seconds(&nothing);
  has_none = isnan(seconds);
  failure_count += unit_test_report("datetime_elapsed_seconds()", "a stopwatch that nobody has started", has_none);
  set_clocks(100, 0);
  struct datetime_stopwatch stopwatch = datetime_start_stopwatch();
  const struct clock_plan broken = {.is_planned = true, .is_broken = true, .time = {.tv_sec = 200}};
  clock_wrapper_plan(&broken);
  seconds = datetime_elapsed_seconds(&stopwatch);
  has_none = isnan(seconds);
  failure_count += unit_test_report("datetime_elapsed_seconds()", "a clock that can't be read any more", has_none);
  stopwatch = datetime_start_stopwatch();
  set_clocks(300, 0);
  seconds = datetime_elapsed_seconds(&stopwatch);
  has_none = isnan(seconds);
  return failure_count + unit_test_report("datetime_elapsed_seconds()", "a clock that couldn't be read at the start", has_none);
}

/**
 * Measure with the real clock: it never goes back.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_real_seconds(void) {
  const struct clock_plan none = {.is_planned = false};
  clock_wrapper_plan(&none);
  struct datetime_stopwatch stopwatch = datetime_start_stopwatch();
  double last = 0.0;
  size_t backward_count = 0;
  for (int i = 0; i < 1000; i++) {
    double seconds = datetime_elapsed_seconds(&stopwatch);
    backward_count += (seconds >= last) ? 0 : 1;
    last = seconds;
  }
  return unit_test_report("datetime_elapsed_seconds()", "the real clock goes on, and never back", backward_count == 0 && last > 0.0 && last < 600.0);
}

/** {@inheritdoc} */
size_t run_clock_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(now_tests) / sizeof(now_tests[0]); i++) {
    failure_count += check_known_time(&now_tests[i]);
  }
  failure_count += check_refused_now();
  failure_count += check_log_time();
  failure_count += check_real_time();
  failure_count += check_known_seconds();
  failure_count += check_no_seconds();
  failure_count += check_real_seconds();
  return failure_count;
}
