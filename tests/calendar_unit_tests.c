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
 * @file calendar_unit_tests.c
 * @brief The tests of every day of the years 0000 to 9999.
 *
 * The days are counted here from one to the next, in the way of a calendar on the wall: each month
 * has its length, and the day after the last one of a month is the first one of the next.
 *
 * Each day is tested at 00:00 and at one more minute. All the 5,259,492,000 minutes of these years
 * take some minutes of time, so they are no test. They were tried once, and each came back right.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/datetime.h"
#include "calendar_unit_tests.h"
#include "test_dates.h"

/**
 * The days from 1970-01-01 to 0000-01-01.
 */
#define FIRST_DAY (-719528)

/**
 * The minutes of a day.
 */
#define MINUTES_PER_DAY 1440

/**
 * How many days gave something wrong, for each function.
 */
struct wrong_counts {

  /**
   * The days that datetime_to_days() counted wrong at 00:00.
   *
   * @var int to_days.
   */
  int to_days;

  /**
   * The days in which it counted a later minute wrong.
   *
   * @var int to_minutes.
   */
  int to_minutes;

  /**
   * The days whose minutes from 0000-01-01T00:00 were counted wrong, or didn't lead there.
   *
   * @var int minutes.
   */
  int minutes;

  /**
   * The days that datetime_from_days() turned into something else.
   *
   * @var int from_days.
   */
  int from_days;

  /**
   * The texts that datetime_format() wrote wrong.
   *
   * @var int format.
   */
  int format;

  /**
   * The texts that datetime_parse() read wrong.
   *
   * @var int parse.
   */
  int parse;

  /**
   * The days behind the end of a month that a function took.
   *
   * @var int behind_month.
   */
  int behind_month;
};

/**
 * Count the days of a month.
 *
 * @param int year
 *   The year, from 0 to 9999.
 * @param int month
 *   The month, from 1 to 12.
 *
 * @return int
 *   The number of days.
 */
static int count_days_of_month(int year, int month) {
  static const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool is_leap = ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0);
  return (month == 2 && is_leap) ? 29 : lengths[month - 1];
}

/**
 * Turn a day and one of its minutes into days, and back.
 *
 * The header promises whole days at 00:00, and that the difference of two results gives the whole
 * minutes between them. So this is what is compared, and no formula of the library.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param int whole_days
 *   The days from 1970-01-01 to its date.
 * @param struct wrong_counts *wrong
 *   Counts what is wrong.
 */
static void check_days(const struct datetime *datetime, int whole_days, struct wrong_counts *wrong) {
  const struct datetime midnight = {.year = datetime->year, .month = datetime->month, .day = datetime->day};
  double midnight_days = UNTOUCHED_DAYS;
  enum datetime_status status = datetime_to_days(&midnight, &midnight_days);
  if (status != DATETIME_OK || midnight_days != whole_days) {
    wrong->to_days++;
  }
  double days = UNTOUCHED_DAYS;
  status = datetime_to_days(datetime, &days);
  long minute_of_day = 60 * datetime->hour + datetime->minute;
  long minute_count = lround(MINUTES_PER_DAY * (days - midnight_days));
  if (status != DATETIME_OK || minute_count != minute_of_day) {
    wrong->to_minutes++;
  }
  struct datetime result = UNTOUCHED_DATE;
  status = datetime_from_days(whole_days + (double)minute_of_day / MINUTES_PER_DAY, &result);
  if (status != DATETIME_OK || !is_same_date(&result, datetime)) {
    wrong->from_days++;
  }
}

/**
 * Count the minutes from the first one of all to a date and time, and add them to the first one.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param int whole_days
 *   The days from 1970-01-01 to its date.
 * @param struct wrong_counts *wrong
 *   Counts what is wrong.
 */
static void check_minutes(const struct datetime *datetime, int whole_days, struct wrong_counts *wrong) {
  const struct datetime first = {0, 1, 1, 0, 0};
  int64_t expected = (int64_t)(whole_days - FIRST_DAY) * MINUTES_PER_DAY + 60 * datetime->hour + datetime->minute;
  int64_t minutes = -1;
  enum datetime_status status = datetime_minutes_between(&first, datetime, &minutes);
  if (status != DATETIME_OK || minutes != expected) {
    wrong->minutes++;
  }
  struct datetime result = UNTOUCHED_DATE;
  status = datetime_add_minutes(&first, expected, &result);
  if (status != DATETIME_OK || !is_same_date(&result, datetime)) {
    wrong->minutes++;
  }
}

/**
 * Turn a date and time into its text, and back.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param struct wrong_counts *wrong
 *   Counts what is wrong.
 */
static void check_text(const struct datetime *datetime, struct wrong_counts *wrong) {
  char expected[ROOM_SIZE];
  int length = snprintf(expected, sizeof(expected), "%04d-%02d-%02dT%02d:%02d", datetime->year, datetime->month, datetime->day, datetime->hour, datetime->minute);
  char text[DATETIME_TEXT_SIZE] = "?";
  enum datetime_status status = datetime_format(datetime, text, sizeof(text));
  if (status != DATETIME_OK || length != TEXT_LENGTH || memcmp(text, expected, sizeof(text)) != 0) {
    wrong->format++;
  }
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status parse_status = datetime_parse(expected, (size_t)length, &result);
  if (parse_status != DATETIME_OK || !is_same_date(&result, datetime)) {
    wrong->parse++;
  }
}

/**
 * Give the day behind the last one of a month to each function that takes a date.
 *
 * @param const struct datetime *datetime
 *   The day, which doesn't exist.
 * @param struct wrong_counts *wrong
 *   Counts what is wrong.
 */
static void check_day_behind_month(const struct datetime *datetime, struct wrong_counts *wrong) {
  char text[ROOM_SIZE];
  int length = snprintf(text, sizeof(text), "%04d-%02d-%02dT12:34", datetime->year, datetime->month, datetime->day);
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status parse_status = datetime_parse(text, (size_t)length, &result);
  double days = UNTOUCHED_DAYS;
  enum datetime_status days_status = datetime_to_days(datetime, &days);
  enum datetime_status format_status = datetime_format(datetime, text, sizeof(text));
  if (parse_status != DATETIME_NO_SUCH_TIME || days_status != DATETIME_NO_SUCH_TIME || format_status != DATETIME_NO_SUCH_TIME) {
    wrong->behind_month++;
  }
}

/**
 * Go through the days of a month, each with a time of its own.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month.
 * @param int first_days
 *   The days from 1970-01-01 to its first day.
 * @param struct wrong_counts *wrong
 *   Counts what is wrong.
 *
 * @return int
 *   The days from 1970-01-01 to the first day of the next month.
 */
static int check_month(int year, int month, int first_days, struct wrong_counts *wrong) {
  int month_length = count_days_of_month(year, month);
  for (int day = 1; day <= month_length; day++) {
    int whole_days = first_days + day - 1;

    // 7 and 1440 have no common divisor, so 1440 days in a row have all the minutes of a day.
    int minute_of_day = 7 * (whole_days - FIRST_DAY) % MINUTES_PER_DAY;
    const struct datetime datetime = {year, month, day, minute_of_day / 60, minute_of_day % 60};
    check_days(&datetime, whole_days, wrong);
    check_minutes(&datetime, whole_days, wrong);
    check_text(&datetime, wrong);
  }
  const struct datetime behind_month = {year, month, month_length + 1, 12, 34};
  check_day_behind_month(&behind_month, wrong);
  return first_days + month_length;
}

/** {@inheritdoc} */
int run_calendar_unit_tests(void) {
  struct wrong_counts wrong = {0};
  int whole_days = FIRST_DAY;
  for (int year = 0; year <= 9999; year++) {
    for (int month = 1; month <= 12; month++) {
      whole_days = check_month(year, month, whole_days, &wrong);
    }
  }
  int failure_count = unit_test_report("datetime_to_days()", wrong.to_days == 0, "each day from 0000 to 9999 is one more than the day before");
  failure_count += unit_test_report("datetime_to_days()", wrong.to_minutes == 0, "a minute of each day from 0000 to 9999 is counted from its 00:00");
  failure_count += unit_test_report("datetime_minutes_between()", wrong.minutes == 0, "a minute of each day from 0000 to 9999 is counted from the first one, and found again");
  failure_count += unit_test_report("datetime_from_days()", wrong.from_days == 0, "each day from 0000 to 9999 comes back with its minute");
  failure_count += unit_test_report("datetime_format()", wrong.format == 0, "each day from 0000 to 9999 has its text");
  failure_count += unit_test_report("datetime_parse()", wrong.parse == 0, "each day from 0000 to 9999 is read from its text");
  failure_count += unit_test_report("the day after a month's last one", wrong.behind_month == 0, "is refused in each month");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
