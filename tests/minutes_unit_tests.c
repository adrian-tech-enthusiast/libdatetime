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
 * @file minutes_unit_tests.c
 * @brief The tests of whole minutes between two dates.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/datetime.h"
#include "minutes_unit_tests.h"
#include "test_dates.h"

/**
 * What a number of minutes holds before each call.
 */
#define UNTOUCHED_MINUTES (-7)

/**
 * All the minutes from 0000-01-01T00:00 to 9999-12-31T23:59: the 3,652,425 days, less one minute.
 */
#define ALL_MINUTES INT64_C(5259491999)

/**
 * Two dates and times, and the minutes from the first to the second one.
 */
struct minutes_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The first one.
   *
   * @var struct datetime start.
   */
  struct datetime start;

  /**
   * The second one.
   *
   * @var struct datetime end.
   */
  struct datetime end;

  /**
   * The minutes between them.
   *
   * @var int64_t minutes.
   */
  int64_t minutes;
};

/**
 * Differences that are known from elsewhere: Python's datetime counts all but the last one, because
 * its first year is 1.
 */
static const struct minutes_test minutes_tests[] = {
  {"the same minute", {2026, 12, 23, 9, 5}, {2026, 12, 23, 9, 5}, 0},
  {"ten minutes", {2026, 12, 23, 9, 5}, {2026, 12, 23, 9, 15}, 10},
  {"ten minutes over midnight and the end of a year", {2026, 12, 31, 23, 55}, {2027, 1, 1, 0, 5}, 10},
  {"a day and a half over a leap day", {2024, 2, 28, 18, 0}, {2024, 3, 1, 6, 0}, 2160},
  {"the same hours without a leap day", {2023, 2, 28, 18, 0}, {2023, 3, 1, 6, 0}, 720},
  {"over the first minute of 1970", {1969, 12, 31, 23, 59}, {1970, 1, 1, 0, 1}, 2},
  {"400 years", {1600, 3, 1, 0, 0}, {2000, 3, 1, 0, 0}, INT64_C(210379680)},
  {"all the minutes that there are", {0, 1, 1, 0, 0}, {9999, 12, 31, 23, 59}, ALL_MINUTES},
};

/**
 * Minutes that lead out of the years 0000 to 9999, and the date and time from which they do.
 */
static const struct minutes_test outside_tests[] = {
  {"one minute after the last one", {9999, 12, 31, 23, 59}, {0}, 1},
  {"one minute before the first one", {0, 1, 1, 0, 0}, {0}, -1},
  {"one minute more than there are", {0, 1, 1, 0, 0}, {0}, ALL_MINUTES + 1},
  {"one minute more than there are, the other way", {9999, 12, 31, 23, 59}, {0}, -ALL_MINUTES - 1},
  {"the largest number of minutes", {2026, 12, 23, 9, 5}, {0}, INT64_MAX},
  {"the largest number of minutes from the last one", {9999, 12, 31, 23, 59}, {0}, INT64_MAX},
  {"the smallest number of minutes", {2026, 12, 23, 9, 5}, {0}, INT64_MIN},
  {"the smallest number of minutes from the first one", {0, 1, 1, 0, 0}, {0}, INT64_MIN},
};

/**
 * Count the minutes from one date and time to another one, and see whether it is the right number.
 *
 * @param const struct datetime *start
 *   The one.
 * @param const struct datetime *end
 *   The other one.
 * @param int64_t expected
 *   The minutes.
 *
 * @return bool
 *   true when it is.
 */
static bool are_minutes_between(const struct datetime *start, const struct datetime *end, int64_t expected) {
  int64_t minutes = UNTOUCHED_MINUTES;
  enum datetime_status status = datetime_minutes_between(start, end, &minutes);
  return status == DATETIME_OK && minutes == expected;
}

/**
 * Add minutes to a date and time, and see whether the result is the right one.
 *
 * @param const struct datetime *start
 *   The date and time.
 * @param int64_t minutes
 *   The minutes.
 * @param const struct datetime *expected
 *   The result.
 *
 * @return bool
 *   true when it is.
 */
static bool is_later_by(const struct datetime *start, int64_t minutes, const struct datetime *expected) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_add_minutes(start, minutes, &result);
  return status == DATETIME_OK && is_same_date(&result, expected);
}

/**
 * Go from the start to the end of each test, and back.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_known_minutes(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(minutes_tests) / sizeof(minutes_tests[0]); i++) {
    const struct minutes_test *test = &minutes_tests[i];
    bool is_right = are_minutes_between(&test->start, &test->end, test->minutes);
    bool is_right_back = are_minutes_between(&test->end, &test->start, -test->minutes);
    failure_count += unit_test_report("datetime_minutes_between()", test->name, is_right && is_right_back);
    is_right = is_later_by(&test->start, test->minutes, &test->end);
    is_right_back = is_later_by(&test->end, -test->minutes, &test->start);
    failure_count += unit_test_report("datetime_add_minutes()", test->name, is_right && is_right_back);
  }
  return failure_count;
}

/**
 * Add minutes that lead out of the range.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_outside(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(outside_tests) / sizeof(outside_tests[0]); i++) {
    const struct minutes_test *test = &outside_tests[i];
    struct datetime result = UNTOUCHED_DATE;
    enum datetime_status status = datetime_add_minutes(&test->start, test->minutes, &result);
    bool is_refused = (status == DATETIME_TOO_LARGE && is_no_date(&result));
    failure_count += unit_test_report("datetime_add_minutes()", test->name, is_refused);
  }
  return failure_count;
}

/**
 * Leave out each argument, and give a date that nobody has filled, one at a time.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_calls(void) {
  const struct datetime right = {2026, 12, 23, 9, 5};
  const struct datetime nothing = {0};
  int64_t minutes = UNTOUCHED_MINUTES;
  enum datetime_status status = datetime_minutes_between(NULL, &right, &minutes);
  size_t failure_count = unit_test_report("datetime_minutes_between()", "a NULL start", status == DATETIME_BAD_ARGUMENT && minutes == 0);
  minutes = UNTOUCHED_MINUTES;
  status = datetime_minutes_between(&right, NULL, &minutes);
  failure_count += unit_test_report("datetime_minutes_between()", "a NULL end", status == DATETIME_BAD_ARGUMENT && minutes == 0);
  minutes = UNTOUCHED_MINUTES;
  status = datetime_minutes_between(&nothing, &right, &minutes);
  failure_count += unit_test_report("datetime_minutes_between()", "a start that nobody has filled", status == DATETIME_NO_SUCH_TIME && minutes == 0);
  minutes = UNTOUCHED_MINUTES;
  status = datetime_minutes_between(&right, &nothing, &minutes);
  failure_count += unit_test_report("datetime_minutes_between()", "an end that nobody has filled", status == DATETIME_NO_SUCH_TIME && minutes == 0);
  status = datetime_minutes_between(&right, &right, NULL);
  failure_count += unit_test_report("datetime_minutes_between()", "a NULL result", status == DATETIME_BAD_ARGUMENT);
  struct datetime result = UNTOUCHED_DATE;
  status = datetime_add_minutes(NULL, 1, &result);
  bool is_refused = (status == DATETIME_BAD_ARGUMENT && is_no_date(&result));
  failure_count += unit_test_report("datetime_add_minutes()", "a NULL date", is_refused);
  result = right;
  status = datetime_add_minutes(&nothing, 1, &result);
  is_refused = (status == DATETIME_NO_SUCH_TIME && is_no_date(&result));
  failure_count += unit_test_report("datetime_add_minutes()", "a date that nobody has filled", is_refused);
  status = datetime_add_minutes(&right, 1, NULL);
  return failure_count + unit_test_report("datetime_add_minutes()", "a NULL result", status == DATETIME_BAD_ARGUMENT);
}

/**
 * Write the minutes into the memory of the date that is read, at each place where they fit.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_memory(void) {
  const struct datetime start = {2026, 12, 31, 23, 55};
  const struct datetime end = {2027, 1, 1, 0, 5};

  // The size of two dates is one of whole numbers of minutes too, and that of one date isn't.
  void *memory = malloc(2 * sizeof(end));
  if (memory == NULL) {
    return unit_test_report("datetime_minutes_between()", "the memory for the test is there", false);
  }
  struct datetime *datetime = memory;
  int64_t *places = memory;
  int wrong_count = 0;
  for (size_t i = 0; i * sizeof(places[0]) < sizeof(end); i++) {
    *datetime = end;
    enum datetime_status status = datetime_minutes_between(&start, datetime, &places[i]);
    wrong_count += (status == DATETIME_OK && places[i] == 10) ? 0 : 1;
    *datetime = start;
    status = datetime_minutes_between(datetime, &end, &places[i]);
    wrong_count += (status == DATETIME_OK && places[i] == 10) ? 0 : 1;
  }
  free(memory);
  return unit_test_report("datetime_minutes_between()", "the minutes at each place in the memory of a date", wrong_count == 0);
}

/**
 * Write the later date and time into the memory of the first one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_same_date(void) {
  const struct datetime later = {2027, 1, 1, 0, 5};
  struct datetime datetime = {2026, 12, 31, 23, 55};
  enum datetime_status status = datetime_add_minutes(&datetime, 10, &datetime);
  bool is_right = (status == DATETIME_OK && is_same_date(&datetime, &later));
  return unit_test_report("datetime_add_minutes()", "the result in the memory of the date", is_right);
}

/**
 * Read a text as days, and see that the function answers as the two others one after the other.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const char *name
 *   What the text is.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_text_days(const char *text, const char *name) {
  size_t length = (text != NULL) ? strlen(text) : 0;
  struct datetime datetime;
  enum datetime_status expected = datetime_parse(text, length, &datetime);
  double expected_days = UNTOUCHED_DAYS;
  (void)datetime_to_days(&datetime, &expected_days); // A text that is refused gives no date, and its days are NaN.
  double days = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_text_to_days(text, length, &days);
  bool is_right = (status == expected && unit_test_is_same_number(days, expected_days));
  return unit_test_report("datetime_text_to_days()", name, is_right);
}

/**
 * Read texts as days.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_texts(void) {
  double days = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_text_to_days("1970-01-02T06:00", TEXT_LENGTH, &days);
  size_t failure_count = unit_test_report("datetime_text_to_days()", "a day and six hours are 1.25", status == DATETIME_OK && days == 1.25);
  days = UNTOUCHED_DAYS;
  status = datetime_text_to_days("1970-01-02 06:00", TEXT_LENGTH, &days);
  bool is_refused = (status == DATETIME_WRONG_FORM && isnan(days));
  failure_count += unit_test_report("datetime_text_to_days()", "a space in place of the T", is_refused);
  days = UNTOUCHED_DAYS;
  status = datetime_text_to_days("2026-02-30T06:00", TEXT_LENGTH, &days);
  is_refused = (status == DATETIME_NO_SUCH_TIME && isnan(days));
  failure_count += unit_test_report("datetime_text_to_days()", "February 30", is_refused);
  status = datetime_text_to_days("1970-01-02T06:00", TEXT_LENGTH, NULL);
  failure_count += unit_test_report("datetime_text_to_days()", "a NULL result", status == DATETIME_BAD_ARGUMENT);
  failure_count += check_text_days("9999-12-31T23:59", "the last minute, as with the two functions");
  failure_count += check_text_days("", "an empty text, as with the two functions");
  return failure_count + check_text_days(NULL, "a NULL text, as with the two functions");
}

/** {@inheritdoc} */
size_t run_minutes_unit_tests(void) {
  size_t failure_count = check_known_minutes();
  failure_count += check_outside();
  failure_count += check_wrong_calls();
  failure_count += check_shared_memory();
  failure_count += check_same_date();
  failure_count += check_texts();
  return failure_count;
}
