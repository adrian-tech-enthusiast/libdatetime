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
 * @file datetime_calendar.c
 * @brief Which days and times there are.
 *
 * Each function that gets a date and time asks here first, so the others count with real days only.
 */

#include <stdbool.h>
#include <num.h>
#include "datetime_calendar.h"

/**
 * The other limits of the numbers. The last day depends on the month.
 */
#define LAST_YEAR 9999
#define LAST_HOUR 23
#define LAST_MINUTE 59

/**
 * The length of February in a leap year.
 */
#define LEAP_FEBRUARY_LENGTH 29

/**
 * Tell whether a year is a leap year of the Gregorian calendar.
 *
 * @param int year
 *   The year.
 *
 * @return bool
 *   true for a leap year.
 */
static bool is_leap_year(int year) {
  // Every fourth year is one, but for the full centuries. Of those, only every
  // fourth is one.
  if (year % 100 == 0) {
    return year % 400 == 0;
  }
  return year % 4 == 0;
}

/**
 * Give the number of days in a month.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month, from 1 to 12.
 *
 * @return int
 *   The number of days.
 */
static int get_month_length(int year, int month) {
  static const int month_lengths[LAST_MONTH] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month == FEBRUARY && is_leap_year(year)) {
    return LEAP_FEBRUARY_LENGTH;
  }
  return month_lengths[month - 1];
}

/**
 * Tell whether the calendar has a day.
 *
 * @param int year
 *   The year: any number, as the other two.
 * @param int month
 *   The month.
 * @param int day
 *   The day.
 *
 * @return bool
 *   true when there is such a day from 0000-01-01 to 9999-12-31.
 */
static bool is_real_day(int year, int month, int day) {
  if (!num_is_int_between(year, 0, LAST_YEAR) || !num_is_int_between(month, 1, LAST_MONTH)) {
    return false;
  }
  int month_length = get_month_length(year, month);
  return num_is_int_between(day, 1, month_length);
}

/** {@inheritdoc} */
bool datetime_internal_is_real(const struct datetime *datetime) {
  if (!is_real_day(datetime->year, datetime->month, datetime->day)) {
    return false;
  }
  return num_is_int_between(datetime->hour, 0, LAST_HOUR) && num_is_int_between(datetime->minute, 0, LAST_MINUTE);
}
