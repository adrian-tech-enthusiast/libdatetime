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
 * @file refusal_unit_tests.c
 * @brief The tests of calls that the library refuses.
 */

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <test.h>
#include <test_arrays.h>
#include "../include/datetime.h"
#include "refusal_unit_tests.h"
#include "test_dates.h"

/**
 * A date and time that doesn't exist.
 */
struct wrong_date {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The date and time. It differs from a right one in one number.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;
};

/**
 * Each number just outside of its limits, and far away from them.
 */
static const struct wrong_date wrong_dates[] = {
  {"year -1", {-1, 6, 15, 12, 30}},
  {"year 10000", {10000, 6, 15, 12, 30}},
  {"the smallest year of an int", {INT_MIN, 6, 15, 12, 30}},
  {"the largest year of an int", {INT_MAX, 6, 15, 12, 30}},
  {"month 0", {2026, 0, 15, 12, 30}},
  {"month 13", {2026, 13, 15, 12, 30}},
  {"the smallest month of an int", {2026, INT_MIN, 15, 12, 30}},
  {"the largest month of an int", {2026, INT_MAX, 15, 12, 30}},
  {"day 0", {2026, 6, 0, 12, 30}},
  {"June 31", {2026, 6, 31, 12, 30}},
  {"February 29 in a year that isn't a leap year", {2026, 2, 29, 12, 30}},
  {"hour -1", {2026, 6, 15, -1, 30}},
  {"hour 24", {2026, 6, 15, 24, 30}},
  {"minute -1", {2026, 6, 15, 12, -1}},
  {"minute 60", {2026, 6, 15, 12, 60}},
};

/**
 * A text that is refused.
 */
struct wrong_text {

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What the function says about it.
   *
   * @var enum datetime_status status.
   */
  enum datetime_status status;
};

/**
 * Each number just outside of its limits, and a text with two mistakes.
 */
static const struct wrong_text wrong_texts[] = {
  {"month 0", "2026-00-10T10:10", DATETIME_NO_SUCH_TIME},
  {"month 13", "2026-13-10T10:10", DATETIME_NO_SUCH_TIME},
  {"month 99", "2026-99-10T10:10", DATETIME_NO_SUCH_TIME},
  {"day 0", "2026-06-00T10:10", DATETIME_NO_SUCH_TIME},
  {"June 31", "2026-06-31T10:10", DATETIME_NO_SUCH_TIME},
  {"July 32", "2026-07-32T10:10", DATETIME_NO_SUCH_TIME},
  {"hour 24", "2026-06-10T24:00", DATETIME_NO_SUCH_TIME},
  {"minute 60", "2026-06-10T10:60", DATETIME_NO_SUCH_TIME},
  {"February 30 in a leap year", "2024-02-30T10:10", DATETIME_NO_SUCH_TIME},
  {"2023 isn't a leap year", "2023-02-29T10:10", DATETIME_NO_SUCH_TIME},
  {"1900 isn't a leap year", "1900-02-29T10:10", DATETIME_NO_SUCH_TIME},
  {"a wrong form is said before a wrong month", "2026-13-10 10:10", DATETIME_WRONG_FORM},
};

/**
 * A number of days that is refused.
 */
struct wrong_days {

  /**
   * What is wrong with it.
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
   * What the function says about them.
   *
   * @var enum datetime_status status.
   */
  enum datetime_status status;
};

/**
 * Each number just outside of the range, and far away from it.
 */
static const struct wrong_days wrong_days[] = {
  {"NaN", NAN, DATETIME_NOT_FINITE},
  {"infinity", INFINITY, DATETIME_NOT_FINITE},
  {"negative infinity", -INFINITY, DATETIME_NOT_FINITE},
  {"one minute before the first day", -719528.0 - 1.0 / 1440.0, DATETIME_TOO_LARGE},
  {"more than half a minute before the first day", -719528.0 - 0.6 / 1440.0, DATETIME_TOO_LARGE},
  {"one day after the last day", 2932897.0, DATETIME_TOO_LARGE},
  {"half a minute after the last minute rounds to the next day", 2932896.0 + 1439.5 / 1440.0, DATETIME_TOO_LARGE},
  {"more than half a minute after the last minute", 2932896.0 + 1439.6 / 1440.0, DATETIME_TOO_LARGE},
  {"a huge finite number", 1.0e308, DATETIME_TOO_LARGE},
  {"a huge negative finite number", -1.0e308, DATETIME_TOO_LARGE},
};

/**
 * Ask for the text of a date and time, and see that it is refused and nothing is written.
 *
 * @param const struct datetime *datetime
 *   The date and time, or NULL.
 * @param size_t size
 *   The size to give to the function, up to ROOM_SIZE.
 * @param enum datetime_status expected
 *   What the function has to say.
 * @param const char *name
 *   What is wrong with the call.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_format(const struct datetime *datetime, size_t size, enum datetime_status expected, const char *name) {
  char text[ROOM_SIZE];
  unit_test_mark_bytes(text, sizeof(text));
  enum datetime_status status = datetime_format(datetime, text, size);
  size_t change_count = unit_test_count_changed_bytes(text, sizeof(text));
  return unit_test_report("datetime_format()", name, status == expected && change_count == 0);
}

/**
 * Ask for the days of a date and time, and see that it is refused and the days are NaN.
 *
 * @param const struct datetime *datetime
 *   The date and time, or NULL.
 * @param enum datetime_status expected
 *   What the function has to say.
 * @param const char *name
 *   What is wrong with the call.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_to_days(const struct datetime *datetime, enum datetime_status expected, const char *name) {
  double days = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_to_days(datetime, &days);
  bool is_refused = (status == expected && isnan(days));
  return unit_test_report("datetime_to_days()", name, is_refused);
}

/**
 * Read a text, and see that it is refused and the result is no date.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param enum datetime_status expected
 *   What the function has to say.
 * @param const char *name
 *   What is wrong with the text.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_parse(const char *text, enum datetime_status expected, const char *name) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(text, TEXT_LENGTH, &result);
  bool is_refused = (status == expected && is_no_date(&result));
  return unit_test_report("datetime_parse()", name, is_refused);
}

/**
 * Turn days into a date and time, and see that they are refused and the result is no date.
 *
 * @param const struct wrong_days *test
 *   The days.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_refused_from_days(const struct wrong_days *test) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_from_days(test->days, &result);
  bool is_refused = (status == test->status && is_no_date(&result));
  return unit_test_report("datetime_from_days()", test->name, is_refused);
}

/**
 * Give each wrong date, text and number of days to the functions that take one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_wrong_values(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(wrong_dates) / sizeof(wrong_dates[0]); i++) {
    failure_count += check_refused_to_days(&wrong_dates[i].datetime, DATETIME_NO_SUCH_TIME, wrong_dates[i].name);
    failure_count += check_refused_format(&wrong_dates[i].datetime, DATETIME_TEXT_SIZE, DATETIME_NO_SUCH_TIME, wrong_dates[i].name);
  }
  for (size_t i = 0; i < sizeof(wrong_texts) / sizeof(wrong_texts[0]); i++) {
    failure_count += check_refused_parse(wrong_texts[i].text, wrong_texts[i].status, wrong_texts[i].name);
  }
  for (size_t i = 0; i < sizeof(wrong_days) / sizeof(wrong_days[0]); i++) {
    failure_count += check_refused_from_days(&wrong_days[i]);
  }
  return failure_count;
}

/**
 * Give a date and time that nobody has filled to the functions that take one.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_empty_date(void) {
  const struct datetime nothing = {0};
  size_t failure_count = check_refused_to_days(&nothing, DATETIME_NO_SUCH_TIME, "a date that nobody has filled");
  return failure_count + check_refused_format(&nothing, DATETIME_TEXT_SIZE, DATETIME_NO_SUCH_TIME, "a date that nobody has filled");
}

/**
 * Leave out each argument, one at a time.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_missing_arguments(void) {
  const struct datetime datetime = {2026, 12, 23, 9, 5};
  size_t failure_count = check_refused_parse(NULL, DATETIME_BAD_ARGUMENT, "a NULL text");
  failure_count += check_refused_to_days(NULL, DATETIME_BAD_ARGUMENT, "a NULL date");
  failure_count += check_refused_format(NULL, DATETIME_TEXT_SIZE, DATETIME_BAD_ARGUMENT, "a NULL date");
  enum datetime_status parse_status = datetime_parse("2026-12-23T09:05", TEXT_LENGTH, NULL);
  failure_count += unit_test_report("datetime_parse()", "a NULL result", parse_status == DATETIME_BAD_ARGUMENT);
  enum datetime_status status = datetime_to_days(&datetime, NULL);
  failure_count += unit_test_report("datetime_to_days()", "a NULL result", status == DATETIME_BAD_ARGUMENT);
  status = datetime_from_days(0.0, NULL);
  failure_count += unit_test_report("datetime_from_days()", "a NULL result", status == DATETIME_BAD_ARGUMENT);
  status = datetime_format(&datetime, NULL, DATETIME_TEXT_SIZE);
  return failure_count + unit_test_report("datetime_format()", "a NULL buffer", status == DATETIME_BAD_ARGUMENT);
}

/**
 * Give a buffer that is too small for a text.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_small_buffers(void) {
  const struct datetime datetime = {2026, 12, 23, 9, 5};
  size_t failure_count = check_refused_format(&datetime, 0, DATETIME_BAD_ARGUMENT, "a buffer without a byte");
  failure_count += check_refused_format(&datetime, 1, DATETIME_BAD_ARGUMENT, "a buffer of one byte");
  return failure_count + check_refused_format(&datetime, DATETIME_TEXT_SIZE - 1, DATETIME_BAD_ARGUMENT, "a buffer without room for the zero byte");
}

/** {@inheritdoc} */
size_t run_refusal_unit_tests(void) {
  size_t failure_count = check_wrong_values();
  failure_count += check_empty_date();
  failure_count += check_missing_arguments();
  failure_count += check_small_buffers();
  return failure_count;
}
