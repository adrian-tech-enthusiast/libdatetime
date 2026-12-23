#include <limits.h>
#include <stdio.h>
#include <test.h>
#include "../include/datetime.h"
#include "calendar.h"
#include "days_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "datetime_to_days()"

/**
 * What a result holds before each call. No date in the tests gives it.
 */
#define UNTOUCHED_DAYS 0.123

/**
 * One date and time, and its days.
 */
struct days_row {

  /**
   * The date and time.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;

  /**
   * The days since 1970-01-01T00:00.
   *
   * @var double days.
   */
  double days;

  /**
   * What the row is for.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Days that are known from elsewhere. The first and the last one come from Python's
 * calendar, whose first year is 1: the year 0 has 366 days.
 */
static const struct days_row days_rows[] = {
    {{1970, 1, 1, 0, 0}, 0.0, "1970-01-01T00:00 is 0"},
    {{1969, 12, 31, 12, 0}, -0.5, "half a day before is -0.5"},
    {{1970, 1, 2, 6, 0}, 1.25, "a day and six hours are 1.25"},
    {{2000, 3, 1, 0, 0}, 11017.0, "2000-03-01 is 11017"},
    {{2000, 2, 29, 0, 0}, 11016.0, "2000-02-29 is the day before"},
    {{0, 1, 1, 0, 0}, -719528.0, "the first day, 0000-01-01"},
    {{9999, 12, 31, 0, 0}, 2932896.0, "the last day, 9999-12-31"}
};

/**
 * One date and time that doesn't exist.
 */
struct refused_row {

  /**
   * The date and time. It differs from a right one in one number.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;

  /**
   * What is wrong with it.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Each number just outside of its limits, and far away from them.
 */
static const struct refused_row refused_rows[] = {
    {{-1, 6, 15, 12, 30}, "year -1"},
    {{10000, 6, 15, 12, 30}, "year 10000"},
    {{INT_MIN, 6, 15, 12, 30}, "the smallest year of an int"},
    {{INT_MAX, 6, 15, 12, 30}, "the largest year of an int"},
    {{2026, 0, 15, 12, 30}, "month 0"},
    {{2026, 13, 15, 12, 30}, "month 13"},
    {{2026, INT_MIN, 15, 12, 30}, "the smallest month of an int"},
    {{2026, 6, 0, 12, 30}, "day 0"},
    {{2026, 6, 31, 12, 30}, "June 31"},
    {{2026, 2, 29, 12, 30}, "February 29 in a year that isn't a leap year"},
    {{2026, 6, 15, -1, 30}, "hour -1"},
    {{2026, 6, 15, 24, 30}, "hour 24"},
    {{2026, 6, 15, 12, -1}, "minute -1"},
    {{2026, 6, 15, 12, 60}, "minute 60"}
};

/**
 * Count the days of a date and time, and compare them.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param double expected
 *   The days that it has to give, to the last bit.
 *
 * @return int
 *   1 when it gives them; otherwise 0.
 */
static int gives_days(const struct datetime *datetime, double expected) {
  double days = UNTOUCHED_DAYS;
  int status = datetime_to_days(datetime, &days);
  return (status == 0 && days == expected);
}

/**
 * Count the days of each row of the two tables.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_rows(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(days_rows) / sizeof(days_rows[0]); i++) {
    int is_right = gives_days(&days_rows[i].datetime, days_rows[i].days);
    failures += unit_test_report(SUBJECT, is_right, days_rows[i].name);
  }
  for (size_t i = 0; i < sizeof(refused_rows) / sizeof(refused_rows[0]); i++) {
    double days = UNTOUCHED_DAYS;
    int status = datetime_to_days(&refused_rows[i].datetime, &days);
    int is_refused = (status == 1 && days == UNTOUCHED_DAYS);
    failures += unit_test_report(SUBJECT, is_refused, refused_rows[i].name);
  }
  return failures;
}

/**
 * Count the days from 1896-01-01 to 1970-01-01 in another way: month by month.
 *
 * @return int
 *   The number of days.
 */
static int count_days_before_1970(void) {
  int day_count = 0;
  for (int year = FIRST_YEAR; year < 1970; year++) {
    for (int month = 1; month <= 12; month++) {
      day_count += count_days_of_month(year, month);
    }
  }
  return day_count;
}

/**
 * Compare the days of one month with a count that goes up by one.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month.
 * @param int first_expected
 *   The days that the first day of the month has to give.
 *
 * @return int
 *   The number of days that gave something wrong.
 */
static int check_month(int year, int month, int first_expected) {
  int wrong_count = 0;
  int month_length = count_days_of_month(year, month);
  for (int day = 1; day <= month_length; day++) {
    const struct datetime datetime = {year, month, day, 0, 0};
    int is_right = gives_days(&datetime, first_expected + day - 1);
    if (is_right == 0) {
      printf("%04d-%02d-%02d is wrong.\n", year, month, day);
      wrong_count++;
    }
  }
  return wrong_count;
}

/**
 * Compare every day from 1896-01-01 to 2104-12-31 with a count that goes up by one.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_day(void) {
  int wrong_count = 0;
  int expected = -count_days_before_1970();
  for (int year = FIRST_YEAR; year <= LAST_YEAR; year++) {
    for (int month = 1; month <= 12; month++) {
      wrong_count += check_month(year, month, expected);
      expected += count_days_of_month(year, month);
    }
  }
  return unit_test_report(SUBJECT, (wrong_count == 0), "each day from 1896 to 2104 is one more than the day before");
}

/**
 * Compare every minute of a day before 1970 and of one after it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_minute(void) {
  int wrong_count = 0;
  for (int minute_of_day = 0; minute_of_day < 1440; minute_of_day++) {
    const struct datetime before = {1969, 12, 30, minute_of_day / 60, minute_of_day % 60};
    const struct datetime after = {2000, 3, 1, minute_of_day / 60, minute_of_day % 60};
    int is_right_before = gives_days(&before, -2.0 + minute_of_day / 1440.0);
    int is_right_after = gives_days(&after, 11017.0 + minute_of_day / 1440.0);
    if (is_right_before == 0 || is_right_after == 0) {
      printf("Minute %d is wrong.\n", minute_of_day);
      wrong_count++;
    }
  }
  return unit_test_report(SUBJECT, (wrong_count == 0), "each minute is its part of the day, before 1970 too");
}

/**
 * Give a NULL date and a NULL result.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_arguments(void) {
  const struct datetime datetime = {2026, 6, 15, 12, 30};
  double days = UNTOUCHED_DAYS;
  int status = datetime_to_days(NULL, &days);
  int failures = unit_test_report(SUBJECT, (status == 1 && days == UNTOUCHED_DAYS), "a NULL date");
  status = datetime_to_days(&datetime, NULL);
  failures += unit_test_report(SUBJECT, (status == 1), "a NULL result");
  return failures;
}

/** {@inheritdoc} */
int run_days_unit_tests(void) {
  int failures = check_rows();
  failures += check_every_day();
  failures += check_every_minute();
  failures += check_missing_arguments();
  return failures;
}
