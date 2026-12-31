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
 * @file datetime_days.c
 * @brief A date and time as minutes and as days since 1970-01-01, and back.
 *
 * Each year begins in March here, so a February 29 is the last day of its year, and moves no other
 * day of it. The calendar repeats after 400 years, which are one cycle. So a day is counted in
 * three steps, and found again in the same three: its cycle, its year in the cycle, and its day in
 * the year.
 *
 * No step loses a minute. The days and the minutes are counted in whole numbers, and only the
 * result is a double, which is rounded once. The next double is less than a thousandth of a second
 * away in all the years from 0 to 9999, so the days are rounded back to the minute from which they
 * came.
 */

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "../include/datetime.h"
#include "datetime_calendar.h"

_Static_assert(INT_MAX >= 2147483647, "libdatetime needs an int of 32 bits: it counts the days of 10,000 years in one");

/**
 * The calendar repeats after 400 years, and these are their days.
 */
#define CYCLE_YEARS 400
#define CYCLE_DAYS 146097

/**
 * The days from 1970-01-01 to the first day, 0000-01-01, and to the last one, 9999-12-31.
 */
#define FIRST_DAY (-719528)
#define LAST_DAY 2932896

_Static_assert(LAST_DAY == FIRST_DAY + 25 * CYCLE_DAYS - 1, "the years 0000 to 9999 are 25 cycles");

/**
 * The days from March 1 of the year -400 to 1970-01-01. The cycles are counted from there, one
 * before the year 0, so that no number of a cycle, a year or a day is below 0.
 */
#define DAYS_BEFORE_1970 865565

_Static_assert(DAYS_BEFORE_1970 == CYCLE_DAYS - (31 + 29) - FIRST_DAY, "January and February 0000 belong to the cycle before");

/**
 * The days of four years, without the leap day at their end.
 */
#define DAYS_OF_FOUR_YEARS 1460

/**
 * The days of 100 years. The last of these years has no leap day, except in the last century of a
 * cycle.
 */
#define DAYS_OF_A_CENTURY 36524

/**
 * The last day of a cycle, counted from 0. It is a leap day.
 */
#define LAST_DAY_OF_CYCLE 146096

_Static_assert(LAST_DAY_OF_CYCLE == CYCLE_DAYS - 1, "the days of a cycle are counted from 0");

/**
 * The number of minutes in an hour and in a day.
 */
#define MINUTES_PER_HOUR 60
#define MINUTES_PER_DAY 1440

/**
 * The first minute of the years 0000 to 9999, and the one behind the last, counted from
 * 1970-01-01T00:00.
 */
#define FIRST_MINUTE ((int64_t)FIRST_DAY * MINUTES_PER_DAY)
#define END_MINUTE (((int64_t)LAST_DAY + 1) * MINUTES_PER_DAY)

/**
 * Count the days of a year before one of its months.
 *
 * The five months from March to July have 153 days, and so have the five after them. The
 * division spreads their 31 and 30 days as the calendar does.
 *
 * @param int march_month
 *   The month: 0 is March, and 11 is February.
 *
 * @return int
 *   The days.
 */
static int count_days_before_month(int march_month) {
  return (153 * march_month + 2) / 5;
}

/**
 * Count the days of a cycle before one of its years.
 *
 * @param int year_of_cycle
 *   The year, from 0 to 399. It begins in March.
 *
 * @return int
 *   The days, with the leap days of the years before.
 */
static int count_days_before_year(int year_of_cycle) {
  return 365 * year_of_cycle + year_of_cycle / 4 - year_of_cycle / 100;
}

/**
 * Count the whole days from 1970-01-01 to a day.
 *
 * This is days_from_civil() by Howard Hinnant, in whole numbers:
 * https://howardhinnant.github.io/date_algorithms.html. It lets each year begin in
 * March, so that a February 29 is the last day of its year.
 *
 * @param int year
 *   The year, from 0 to 9999.
 * @param int month
 *   The month, from 1 to 12.
 * @param int day
 *   The day, from 1 to the length of the month.
 *
 * @return int
 *   The days, negative before 1970-01-01.
 */
static int count_whole_days(int year, int month, int day) {
  int march_year = year + CYCLE_YEARS;
  int march_month = month - MARCH;

  // January and February are the last two months of the year before.
  if (month <= FEBRUARY) {
    march_year--;
    march_month += LAST_MONTH;
  }
  int cycle = march_year / CYCLE_YEARS;
  int year_of_cycle = march_year % CYCLE_YEARS;
  int day_of_year = count_days_before_month(march_month) + day - 1;
  int day_of_cycle = count_days_before_year(year_of_cycle) + day_of_year;
  return cycle * CYCLE_DAYS + day_of_cycle - DAYS_BEFORE_1970;
}

/**
 * Find the year in which a day of a cycle is.
 *
 * Without the leap days, each year has 365 days. So the leap days up to this day are taken off
 * first. There is one in four years, none at the end of a century, and one at the end of the cycle.
 *
 * The first division counts some leap days too early. That changes no year: a leap day is the last
 * day of its year, and the days right before it belong to the same one.
 *
 * @param int day_of_cycle
 *   The day, from 0 to 146096.
 *
 * @return int
 *   The year, from 0 to 399.
 */
static int find_year_of_cycle(int day_of_cycle) {
  int leap_days = day_of_cycle / DAYS_OF_FOUR_YEARS - day_of_cycle / DAYS_OF_A_CENTURY + day_of_cycle / LAST_DAY_OF_CYCLE;
  return (day_of_cycle - leap_days) / 365;
}

/**
 * Turn whole days back into a date, at midnight: the way back of count_whole_days().
 *
 * This is civil_from_days() by Howard Hinnant, in whole numbers:
 * https://howardhinnant.github.io/date_algorithms.html.
 *
 * @param int whole_days
 *   The days from 1970-01-01, inside the range of struct datetime.
 *
 * @return struct datetime
 *   The date, with hour and minute 0.
 */
static struct datetime date_from_whole_days(int whole_days) {
  int total_days = whole_days + DAYS_BEFORE_1970;
  int cycle = total_days / CYCLE_DAYS;
  int day_of_cycle = total_days % CYCLE_DAYS;
  int year_of_cycle = find_year_of_cycle(day_of_cycle);
  int day_of_year = day_of_cycle - count_days_before_year(year_of_cycle);

  // The way back of count_days_before_month().
  int march_month = (5 * day_of_year + 2) / 153;
  struct datetime date = {
    .year = (cycle - 1) * CYCLE_YEARS + year_of_cycle,
    .month = march_month + MARCH,
    .day = day_of_year - count_days_before_month(march_month) + 1,
  };

  // January and February are the last two months of the year before.
  if (date.month > LAST_MONTH) {
    date.year++;
    date.month -= LAST_MONTH;
  }
  return date;
}

/**
 * Turn days into minutes, rounded to the nearest one.
 *
 * @param double days
 *   The days: any finite number.
 *
 * @return double
 *   The minutes, a whole number. A tie goes to the later minute. Days whose minutes no double holds
 *   become infinity.
 */
static double round_to_minute(double days) {
  double minutes = days * MINUTES_PER_DAY;
  double whole_minutes = floor(minutes);

  // The part behind the whole minutes is compared, because adding 0.5 would send the number just
  // below a half to the later minute too. The library is compiled with -ffp-contract=off: joined
  // with the product above, this difference would be another one next to half a minute.
  double part_of_minute = minutes - whole_minutes;
  return (part_of_minute >= 0.5) ? whole_minutes + 1.0 : whole_minutes;
}

/**
 * Turn minutes into a date and time.
 *
 * @param int64_t minutes
 *   The minutes since 1970-01-01T00:00, inside the range.
 *
 * @return struct datetime
 *   The date and time.
 */
static struct datetime split_minutes(int64_t minutes) {
  // Counted from the first day, no minute is below 0, and both divisions round down.
  int64_t minute_count = minutes - FIRST_MINUTE;
  int day_count = (int)(minute_count / MINUTES_PER_DAY);
  int minute_of_day = (int)(minute_count % MINUTES_PER_DAY);
  struct datetime datetime = date_from_whole_days(FIRST_DAY + day_count);
  datetime.hour = minute_of_day / MINUTES_PER_HOUR;
  datetime.minute = minute_of_day % MINUTES_PER_HOUR;
  return datetime;
}

/**
 * Count the minutes from 1970-01-01T00:00 to a date and time.
 *
 * @param const struct datetime *datetime
 *   The date and time: one that exists.
 *
 * @return int64_t
 *   The minutes, negative before 1970.
 */
static int64_t count_minutes(const struct datetime *datetime) {
  int whole_days = count_whole_days(datetime->year, datetime->month, datetime->day);
  int minute_of_day = MINUTES_PER_HOUR * datetime->hour + datetime->minute;
  return (int64_t)whole_days * MINUTES_PER_DAY + minute_of_day;
}

/**
 * Look at a date and time of the caller before it is counted.
 *
 * @param const struct datetime *datetime
 *   The date and time, or NULL.
 *
 * @return enum datetime_status
 *   DATETIME_OK, DATETIME_BAD_ARGUMENT for NULL, or DATETIME_NO_SUCH_TIME.
 */
static enum datetime_status check_datetime(const struct datetime *datetime) {
  if (datetime == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  return datetime_internal_is_real(datetime) ? DATETIME_OK : DATETIME_NO_SUCH_TIME;
}

/**
 * Turn minutes into a date and time.
 *
 * @param int64_t minutes
 *   The minutes since 1970-01-01T00:00: any number.
 * @param struct datetime *datetime_out
 *   Receives the date and time; its month is 0 when there is none.
 *
 * @return bool
 *   true when the minute is one of the years 0000 to 9999.
 */
static bool from_minutes(int64_t minutes, struct datetime *datetime_out) {
  if (minutes < FIRST_MINUTE || minutes >= END_MINUTE) {
    *datetime_out = (struct datetime){.month = 0};
    return false;
  }
  *datetime_out = split_minutes(minutes);
  return true;
}

/** {@inheritdoc} */
enum datetime_status datetime_to_days(const struct datetime *datetime, double *days_out) {
  if (days_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  enum datetime_status status = check_datetime(datetime);

  // The days may stand in the memory of the date, so it is read before anything is written. The
  // minutes since 1970 are a whole number, so only the division rounds.
  int64_t minutes = (status == DATETIME_OK) ? count_minutes(datetime) : 0;
  *days_out = (status == DATETIME_OK) ? (double)minutes / MINUTES_PER_DAY : (double)NAN;
  return status;
}

/** {@inheritdoc} */
enum datetime_status datetime_text_to_days(const char *text, size_t length, double *days_out) {
  if (days_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  struct datetime datetime;
  enum datetime_status status = datetime_parse(text, length, &datetime);
  if (status != DATETIME_OK) {
    *days_out = (double)NAN;
    return status;
  }
  return datetime_to_days(&datetime, days_out);
}

/** {@inheritdoc} */
enum datetime_status datetime_from_days(double days, struct datetime *datetime_out) {
  if (datetime_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  *datetime_out = (struct datetime){.month = 0};
  if (!isfinite(days)) {
    return DATETIME_NOT_FINITE;
  }
  double minutes = round_to_minute(days);
  if (minutes < (double)FIRST_MINUTE || minutes >= (double)END_MINUTE) {
    return DATETIME_TOO_LARGE;
  }
  *datetime_out = split_minutes((int64_t)minutes);
  return DATETIME_OK;
}

/** {@inheritdoc} */
enum datetime_status datetime_minutes_between(const struct datetime *start, const struct datetime *end, int64_t *minutes_out) {
  if (minutes_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  enum datetime_status status = check_datetime(start);
  if (status == DATETIME_OK) {
    status = check_datetime(end);
  }
  *minutes_out = (status == DATETIME_OK) ? count_minutes(end) - count_minutes(start) : 0;
  return status;
}

/** {@inheritdoc} */
enum datetime_status datetime_add_minutes(const struct datetime *datetime, int64_t minutes, struct datetime *datetime_out) {
  if (datetime_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }
  enum datetime_status status = check_datetime(datetime);
  if (status != DATETIME_OK) {
    *datetime_out = (struct datetime){.month = 0};
    return status;
  }

  // The result may be the date and time itself, so it is read before anything is written.
  int64_t start_minutes = count_minutes(datetime);
  *datetime_out = (struct datetime){.month = 0};

  // No sum is too large for the type: a number above all minutes of the range is refused first.
  int64_t largest_step = END_MINUTE - FIRST_MINUTE;
  if (minutes > largest_step || minutes < -largest_step) {
    return DATETIME_TOO_LARGE;
  }
  bool is_in_range = from_minutes(start_minutes + minutes, datetime_out);
  return is_in_range ? DATETIME_OK : DATETIME_TOO_LARGE;
}
