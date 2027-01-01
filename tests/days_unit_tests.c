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
 * @file days_unit_tests.c
 * @brief The tests of a date and its days.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "../include/datetime.h"
#include "days_unit_tests.h"
#include "test_dates.h"

/**
 * One number of days, and a date and time.
 */
struct days_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The days since 1970-01-01T00:00.
   *
   * @var double days.
   */
  double days;

  /**
   * The date and time.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;
};

/**
 * Days that are known from elsewhere. The first and the last one come from Python's
 * calendar, whose first year is 1: the year 0 has 366 days.
 *
 * The one of 1969-12-24T12:12 is -10788 / 1440, rounded once by Python's fractions. The whole days
 * and the part of the day, added as two doubles, give the number beside it, -7.491666666666667.
 */
static const struct days_test exact_tests[] = {
  {"1970-01-01T00:00 is 0", 0.0, {1970, 1, 1, 0, 0}},
  {"half a day before is -0.5", -0.5, {1969, 12, 31, 12, 0}},
  {"a day and six hours are 1.25", 1.25, {1970, 1, 2, 6, 0}},
  {"2000-03-01 is 11017", 11017.0, {2000, 3, 1, 0, 0}},
  {"2000-02-29 is the day before", 11016.0, {2000, 2, 29, 0, 0}},
  {"the first day, 0000-01-01", -719528.0, {0, 1, 1, 0, 0}},
  {"the last day, 9999-12-31", 2932896.0, {9999, 12, 31, 0, 0}},
  {"the last minute", 2932896.0 + 1439.0 / 1440.0, {9999, 12, 31, 23, 59}},
  {"1969-12-24T12:12 is rounded once", -7.491666666666666, {1969, 12, 24, 12, 12}},
};

/**
 * Days between two minutes, and the minute that they are rounded to.
 */
static const struct days_test rounded_tests[] = {
  {"-0.0 is 1970-01-01T00:00", -0.0, {1970, 1, 1, 0, 0}},
  {"less than half a minute stays", 0.4 / 1440.0, {1970, 1, 1, 0, 0}},
  {"more than half a minute goes up", 0.6 / 1440.0, {1970, 1, 1, 0, 1}},
  {"the number just below half a minute stays", 0.49999999999999994 / 1440.0, {1970, 1, 1, 0, 0}},
  {"half a minute ties to the later minute", 0.5 / 1440.0, {1970, 1, 1, 0, 1}},
  {"the last number below a half, whose minutes are rounded to the half", -719527.9996527778, {0, 1, 1, 0, 1}},
  {"a fraction before 0 stays", -0.4 / 1440.0, {1970, 1, 1, 0, 0}},
  {"more than half a minute before goes to the minute before", -0.6 / 1440.0, {1969, 12, 31, 23, 59}},
  {"half a minute before ties to the later minute", -0.5 / 1440.0, {1970, 1, 1, 0, 0}},
  {"one minute and a half ties up", 1.5 / 1440.0, {1970, 1, 1, 0, 2}},
  {"half a minute before 23:59 ties to the later minute", -1.5 / 1440.0, {1969, 12, 31, 23, 59}},
  {"a time that rounds to 24:00 is 00:00 of the next day", 1439.6 / 1440.0, {1970, 1, 2, 0, 0}},
  {"2026-12-31 at 23:59:36 rounds to 2027-01-01T00:00", 20818.0 + 1439.6 / 1440.0, {2027, 1, 1, 0, 0}},
  {"half a minute before the first day rounds to it", -719528.0 - 0.5 / 1440.0, {0, 1, 1, 0, 0}},
  {"half a minute before the last minute ties to it", 2932896.0 + 1438.5 / 1440.0, {9999, 12, 31, 23, 59}},
};

/**
 * One date and time, and a later one.
 */
struct later_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The date and time.
   *
   * @var struct datetime start.
   */
  struct datetime start;

  /**
   * The later one.
   *
   * @var struct datetime later.
   */
  struct datetime later;
};

/**
 * One day later, at the end of February and of the year.
 */
static const struct later_test next_day_tests[] = {
  {"2026-02-28 and one day is 2026-03-01", {2026, 2, 28, 0, 0}, {2026, 3, 1, 0, 0}},
  {"2024-02-28 and one day is 2024-02-29", {2024, 2, 28, 0, 0}, {2024, 2, 29, 0, 0}},
  {"2026-12-31 and one day is 2027-01-01", {2026, 12, 31, 0, 0}, {2027, 1, 1, 0, 0}},
};

/**
 * One minute later, at both ends of the range and in the middle. At the last year, the numbers
 * that a double can hold lie farthest apart.
 */
static const struct later_test next_minute_tests[] = {
  {"the second minute is one minute after the first one", {0, 1, 1, 0, 0}, {0, 1, 1, 0, 1}},
  {"the first minute of 1970 is one minute after the one before", {1969, 12, 31, 23, 59}, {1970, 1, 1, 0, 0}},
  {"the last minute is one minute after the one before", {9999, 12, 31, 23, 58}, {9999, 12, 31, 23, 59}},
};

/**
 * Tell whether a date and time has a number of days, to the last bit.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param double expected
 *   The days.
 *
 * @return bool
 *   true when it does.
 */
static bool has_days(const struct datetime *datetime, double expected) {
  double days = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_to_days(datetime, &days);
  return status == DATETIME_OK && days == expected;
}

/**
 * Tell whether a date and time is the one of a number of days.
 *
 * @param double days
 *   The days.
 * @param const struct datetime *expected
 *   The date and time.
 *
 * @return bool
 *   true when it is.
 */
static bool is_date_of_days(double days, const struct datetime *expected) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_from_days(days, &result);
  return status == DATETIME_OK && is_same_date(&result, expected);
}

/**
 * Go both ways with each date whose days are known, and one way with the rounded ones.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_known_days(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(exact_tests) / sizeof(exact_tests[0]); i++) {
    const struct days_test *test = &exact_tests[i];
    bool is_right = has_days(&test->datetime, test->days);
    failure_count += unit_test_report("datetime_to_days()", test->name, is_right);
    is_right = is_date_of_days(test->days, &test->datetime);
    failure_count += unit_test_report("datetime_from_days()", test->name, is_right);
  }
  for (size_t i = 0; i < sizeof(rounded_tests) / sizeof(rounded_tests[0]); i++) {
    bool is_right = is_date_of_days(rounded_tests[i].days, &rounded_tests[i].datetime);
    failure_count += unit_test_report("datetime_from_days()", rounded_tests[i].name, is_right);
  }
  return failure_count;
}

/**
 * Add a day to the days of a date, and turn them back.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_next_days(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(next_day_tests) / sizeof(next_day_tests[0]); i++) {
    double days = UNTOUCHED_DAYS;
    enum datetime_status status = datetime_to_days(&next_day_tests[i].start, &days);
    bool is_right = (status == DATETIME_OK && is_date_of_days(days + 1.0, &next_day_tests[i].later));
    failure_count += unit_test_report("datetime_from_days()", next_day_tests[i].name, is_right);
  }
  return failure_count;
}

/**
 * Turn the difference of two minutes that follow one another into whole minutes.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_next_minutes(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(next_minute_tests) / sizeof(next_minute_tests[0]); i++) {
    double days = UNTOUCHED_DAYS;
    double later_days = UNTOUCHED_DAYS;
    enum datetime_status status = datetime_to_days(&next_minute_tests[i].start, &days);
    enum datetime_status later_status = datetime_to_days(&next_minute_tests[i].later, &later_days);
    long minute_count = lround(1440.0 * (later_days - days));
    bool is_right = (status == DATETIME_OK && later_status == DATETIME_OK && minute_count == 1);
    failure_count += unit_test_report("datetime_to_days()", next_minute_tests[i].name, is_right);
  }
  return failure_count;
}

/**
 * Write the days of a date into the memory of the date, at each place where a double fits: over the
 * year and the month, over the day and the hour, and over the minute.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_memory(void) {
  struct datetime apart = {.year = 2026, .month = 12, .day = 23, .hour = 9, .minute = 5};
  double expected = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_to_days(&apart, &expected);

  // The size of two dates is one of whole doubles too, and that of one date isn't.
  void *memory = malloc(2 * sizeof(apart));
  if (memory == NULL) {
    return unit_test_report("datetime_to_days()", "the memory for the test is there", false);
  }
  struct datetime *datetime = memory;
  double *places = memory;
  int wrong_count = 0;
  for (size_t i = 0; i * sizeof(places[0]) < sizeof(apart); i++) {
    *datetime = apart;
    enum datetime_status place_status = datetime_to_days(datetime, &places[i]);
    wrong_count += (place_status == DATETIME_OK && places[i] == expected) ? 0 : 1;
  }
  free(memory);
  return unit_test_report("datetime_to_days()", "the days at each place in the memory of the date", status == DATETIME_OK && wrong_count == 0);
}

/** {@inheritdoc} */
size_t run_days_unit_tests(void) {
  size_t failure_count = check_known_days();
  failure_count += check_next_days();
  failure_count += check_next_minutes();
  failure_count += check_shared_memory();
  return failure_count;
}
