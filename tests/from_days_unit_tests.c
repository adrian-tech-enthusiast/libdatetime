#include <math.h>
#include <stdio.h>
#include <test.h>
#include "../include/datetime.h"
#include "from_days_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "datetime_from_days()"

/**
 * What a days result holds before each call. No date in the tests gives it.
 */
#define UNTOUCHED_DAYS -999999.0

/**
 * What a result holds before each call. It is no date, so a call that writes shows.
 */
static const struct datetime untouched = {-1, -2, -3, -4, -5};

/**
 * One number of days, and the date and time it has to give.
 */
struct from_days_row {

  /**
   * The days since 1970-01-01T00:00.
   *
   * @var double days.
   */
  double days;

  /**
   * The date and time that it has to give.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;

  /**
   * What the row is for.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Days that are known from elsewhere, and the minutes around them.
 */
static const struct from_days_row from_days_rows[] = {
    {0.0, {1970, 1, 1, 0, 0}, "0 is 1970-01-01T00:00"},
    {-0.0, {1970, 1, 1, 0, 0}, "-0.0 is the same"},
    {-0.5, {1969, 12, 31, 12, 0}, "-0.5 is half a day before"},
    {1.25, {1970, 1, 2, 6, 0}, "1.25 is a day and six hours"},
    {11017.0, {2000, 3, 1, 0, 0}, "11017 is 2000-03-01"},
    {-719528.0, {0, 1, 1, 0, 0}, "the first day, 0000-01-01"},
    {2932896.0, {9999, 12, 31, 0, 0}, "the last day at midnight"},
    {2932896.0 + 1439.0 / 1440.0, {9999, 12, 31, 23, 59}, "the last minute"},
    {0.4 / 1440.0, {1970, 1, 1, 0, 0}, "less than half a minute stays"},
    {0.6 / 1440.0, {1970, 1, 1, 0, 1}, "more than half a minute goes up"},
    {0.49999999999999994 / 1440.0, {1970, 1, 1, 0, 0}, "the number just below half a minute stays"},
    {0.5 / 1440.0, {1970, 1, 1, 0, 1}, "half a minute ties to the later minute"},
    {-0.4 / 1440.0, {1970, 1, 1, 0, 0}, "a fraction before 0 stays"},
    {-0.6 / 1440.0, {1969, 12, 31, 23, 59}, "more than half a minute before goes to the minute before"},
    {-0.5 / 1440.0, {1970, 1, 1, 0, 0}, "half a minute before ties to the later minute"},
    {1.5 / 1440.0, {1970, 1, 1, 0, 2}, "one minute and a half ties up"},
    {-1.5 / 1440.0, {1969, 12, 31, 23, 59}, "half a minute before 23:59 ties to the later minute"},
    {1439.6 / 1440.0, {1970, 1, 2, 0, 0}, "a time that rounds to 24:00 is 00:00 of the next day"},
    {20818.0 + 1439.6 / 1440.0, {2027, 1, 1, 0, 0}, "2026-12-31 at 23:59:36 rounds to 2027-01-01T00:00"},
    {-719528.0 - 0.5 / 1440.0, {0, 1, 1, 0, 0}, "half a minute before the first day rounds to it"},
    {2932896.0 + 1438.5 / 1440.0, {9999, 12, 31, 23, 59}, "half a minute before the last minute ties to it"}
};

/**
 * One number of days that has to be refused.
 */
struct refused_row {

  /**
   * The days since 1970-01-01T00:00.
   *
   * @var double days.
   */
  double days;

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Each number just outside of the range, and far away from it.
 */
static const struct refused_row refused_rows[] = {
    {NAN, "NaN"},
    {INFINITY, "infinity"},
    {-INFINITY, "negative infinity"},
    {-719528.0 - 1.0 / 1440.0, "one minute before the first day"},
    {-719528.0 - 0.6 / 1440.0, "more than half a minute before the first day"},
    {2932897.0, "one day after the last day"},
    {2932896.0 + 1440.0 / 1440.0, "one minute after the last minute"},
    {2932896.0 + 1439.5 / 1440.0, "half a minute after the last minute rounds to the next day"},
    {2932896.0 + 1439.6 / 1440.0, "more than half a minute after the last minute"},
    {1.0e308, "a huge finite number"},
    {-1.0e308, "a huge negative finite number"}
};

/**
 * One date and time, and the one a day later.
 */
struct next_day_row {

  /**
   * The date and time.
   *
   * @var struct datetime start.
   */
  struct datetime start;

  /**
   * The date and time a day later.
   *
   * @var struct datetime expected.
   */
  struct datetime expected;

  /**
   * What the row is for.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * The days at the end of February and of the year.
 */
static const struct next_day_row next_day_rows[] = {
    {{2026, 2, 28, 0, 0}, {2026, 3, 1, 0, 0}, "2026-02-28 and one day is 2026-03-01"},
    {{2024, 2, 28, 0, 0}, {2024, 2, 29, 0, 0}, "2024-02-28 and one day is 2024-02-29"},
    {{2026, 12, 31, 0, 0}, {2027, 1, 1, 0, 0}, "2026-12-31 and one day is 2027-01-01"}
};

/**
 * Tell whether two dates and times have the same five numbers.
 *
 * @param const struct datetime *first
 *   The one.
 * @param const struct datetime *second
 *   The other.
 *
 * @return int
 *   1 when all five are the same; otherwise 0.
 */
static int are_equal(const struct datetime *first, const struct datetime *second) {
  int is_same_day = (first->year == second->year && first->month == second->month && first->day == second->day);
  return (is_same_day == 1 && first->hour == second->hour && first->minute == second->minute);
}

/**
 * Give days, and compare what the function says and writes.
 *
 * @param double days
 *   The days since 1970-01-01T00:00.
 * @param const struct datetime *expected
 *   What the result has to hold afterwards.
 *
 * @return int
 *   1 when both are right; otherwise 0.
 */
static int gives_datetime(double days, const struct datetime *expected) {
  struct datetime result = untouched;
  int status = datetime_from_days(days, &result);
  int is_same = are_equal(&result, expected);
  return (status == 0 && is_same == 1);
}

/**
 * Check each row of the tables.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_rows(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(from_days_rows) / sizeof(from_days_rows[0]); i++) {
    int is_right = gives_datetime(from_days_rows[i].days, &from_days_rows[i].datetime);
    failures += unit_test_report(SUBJECT, is_right, from_days_rows[i].name);
  }
  for (size_t i = 0; i < sizeof(refused_rows) / sizeof(refused_rows[0]); i++) {
    struct datetime result = untouched;
    int status = datetime_from_days(refused_rows[i].days, &result);
    int unchanged = are_equal(&result, &untouched);
    int is_refused = (status == 1 && unchanged == 1);
    failures += unit_test_report(SUBJECT, is_refused, refused_rows[i].name);
  }
  return failures;
}

/**
 * Count the days of a month, in a way the library does not use.
 *
 * @param int year
 *   The year, from 0 to 9999.
 * @param int month
 *   The month, from 1 to 12.
 *
 * @return int
 *   The number of days.
 */
static int days_in_month(int year, int month) {
  static const int month_lengths[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int is_leap = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0));
  if (month == 2 && is_leap == 1) {
    return 29;
  }
  return month_lengths[month - 1];
}

/**
 * Go from a date to its days and back, and compare it with itself.
 *
 * @param const struct datetime *date
 *   The date and time.
 *
 * @return int
 *   1 when the way back gives it; otherwise 0.
 */
static int round_trips(const struct datetime *date) {
  double days = UNTOUCHED_DAYS;
  int status = datetime_to_days(date, &days);
  if (status != 0) {
    return 0;
  }
  struct datetime result = untouched;
  int back_status = datetime_from_days(days, &result);
  int is_same = are_equal(&result, date);
  return (back_status == 0 && is_same == 1);
}

/**
 * Go from every day of one month and back.
 *
 * @param int year
 *   The year of the month.
 * @param int month
 *   The month.
 *
 * @return int
 *   The number of days that gave something wrong.
 */
static int check_month(int year, int month) {
  int wrong_count = 0;
  int month_length = days_in_month(year, month);
  for (int day = 1; day <= month_length; day++) {
    struct datetime date = {year, month, day, 0, 0};
    int is_right = round_trips(&date);
    if (is_right == 0) {
      printf("%04d-%02d-%02d is wrong.\n", year, month, day);
      wrong_count++;
    }
  }
  return wrong_count;
}

/**
 * Go from every day from 0000-01-01 to 9999-12-31 and back.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_day(void) {
  int wrong_count = 0;
  for (int year = 0; year <= 9999; year++) {
    for (int month = 1; month <= 12; month++) {
      wrong_count += check_month(year, month);
    }
  }
  return unit_test_report(SUBJECT, (wrong_count == 0), "each day from 0000 to 9999 and back gives the same date");
}

/**
 * Go from every minute of one day and back.
 *
 * @param int year
 *   The year of the day.
 * @param int month
 *   The month of the day.
 * @param int day
 *   The day of the month.
 *
 * @return int
 *   The number of minutes that gave something wrong.
 */
static int check_minutes_for_day(int year, int month, int day) {
  int wrong_count = 0;
  for (int minute_of_day = 0; minute_of_day < 1440; minute_of_day++) {
    struct datetime date = {year, month, day, minute_of_day / 60, minute_of_day % 60};
    int is_right = round_trips(&date);
    if (is_right == 0) {
      printf("%04d-%02d-%02d minute %d is wrong.\n", year, month, day, minute_of_day);
      wrong_count++;
    }
  }
  return wrong_count;
}

/**
 * Go from every minute of a leap day and of a normal day and back.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_minute(void) {
  int wrong_count = check_minutes_for_day(2024, 2, 29);
  wrong_count += check_minutes_for_day(2026, 2, 28);
  return unit_test_report(SUBJECT, (wrong_count == 0), "each minute of a leap day and of a normal day and back gives the same time");
}

/**
 * Check one row of the days-later table.
 *
 * @param const struct next_day_row *row
 *   The date and time, and the one a day later.
 *
 * @return int
 *   1 when the way through days gives the date a day later; otherwise 0.
 */
static int gives_next_day(const struct next_day_row *row) {
  double days = UNTOUCHED_DAYS;
  int status = datetime_to_days(&row->start, &days);
  if (status != 0) {
    return 0;
  }
  double later_days = days + 1.0;
  struct datetime result = untouched;
  int back_status = datetime_from_days(later_days, &result);
  int is_same = are_equal(&result, &row->expected);
  return (back_status == 0 && is_same == 1);
}

/**
 * Check the dates a day later through days.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_next_days(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(next_day_rows) / sizeof(next_day_rows[0]); i++) {
    int is_right = gives_next_day(&next_day_rows[i]);
    failures += unit_test_report(SUBJECT, is_right, next_day_rows[i].name);
  }
  return failures;
}

/**
 * Give a NULL result.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_argument(void) {
  int status = datetime_from_days(0.0, NULL);
  return unit_test_report(SUBJECT, (status == 1), "a NULL result");
}

/** {@inheritdoc} */
int run_from_days_unit_tests(void) {
  int failures = check_rows();
  failures += check_every_day();
  failures += check_every_minute();
  failures += check_next_days();
  failures += check_missing_argument();
  return failures;
}
