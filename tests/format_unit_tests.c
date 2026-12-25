#include <stdio.h>
#include <string.h>
#include <test.h>
#include "../include/datetime.h"
#include "format_unit_tests.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "datetime_format()"

/**
 * The length of a right text, without its zero byte.
 */
#define TEXT_LENGTH 16

/**
 * The room for a text: more than DATETIME_TEXT_SIZE, so that writing past it shows.
 */
#define TEXT_SIZE 32

/**
 * What every byte of a result holds before each call. No text of a date has it, so
 * a call that writes, or writes past its end, shows.
 */
#define UNTOUCHED_TEXT '?'

/**
 * What a parsed result holds before each call. It is no date, so a call that writes shows.
 */
static const struct datetime untouched = {-1, -2, -3, -4, -5};

/**
 * One date and time, and the text it has to write.
 */
struct format_row {

  /**
   * The date and time.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;

  /**
   * The text it has to write.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * What the row is for.
   *
   * @var const char *name.
   */
  const char *name;
};

/**
 * Texts that are known from the form.
 */
static const struct format_row format_rows[] = {
    {{2026, 12, 23, 9, 5}, "2026-12-23T09:05", "each number is in its own place"},
    {{0, 1, 1, 0, 0}, "0000-01-01T00:00", "the first day"},
    {{9999, 12, 31, 23, 59}, "9999-12-31T23:59", "the last minute"},
    {{2026, 1, 2, 3, 4}, "2026-01-02T03:04", "each number is padded with a zero"},
    {{0, 2, 29, 0, 0}, "0000-02-29T00:00", "year 0 is a leap year"},
    {{2000, 2, 29, 23, 59}, "2000-02-29T23:59", "2000 is a leap year"}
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
 * Each number just outside of its limits.
 */
static const struct refused_row refused_rows[] = {
    {{-1, 6, 15, 12, 30}, "year -1"},
    {{10000, 6, 15, 12, 30}, "year 10000"},
    {{2026, 0, 15, 12, 30}, "month 0"},
    {{2026, 13, 15, 12, 30}, "month 13"},
    {{2026, 6, 0, 12, 30}, "day 0"},
    {{2026, 6, 31, 12, 30}, "June 31"},
    {{2026, 2, 29, 12, 30}, "February 29 in a year that isn't a leap year"},
    {{2026, 6, 15, -1, 30}, "hour -1"},
    {{2026, 6, 15, 24, 30}, "hour 24"},
    {{2026, 6, 15, 12, -1}, "minute -1"},
    {{2026, 6, 15, 12, 60}, "minute 60"}
};

/**
 * Sizes that are too small: none, one, and one less than the size a text needs.
 */
static const size_t small_sizes[] = {0, 1, DATETIME_TEXT_SIZE - 1};

/**
 * Fill every byte of a buffer with the untouched value.
 *
 * @param char *text
 *   The buffer.
 * @param size_t size
 *   The number of bytes.
 */
static void fill_buffer(char *text, size_t size) {
  for (size_t i = 0; i < size; i++) {
    text[i] = UNTOUCHED_TEXT;
  }
}

/**
 * Tell whether every byte of a buffer still holds the untouched value.
 *
 * @param const char *text
 *   The buffer.
 * @param size_t size
 *   The number of bytes.
 *
 * @return int
 *   1 when each byte is the untouched value; otherwise 0.
 */
static int buffer_is_untouched(const char *text, size_t size) {
  int is_untouched = 1;
  for (size_t i = 0; i < size; i++) {
    if (text[i] != UNTOUCHED_TEXT) {
      is_untouched = 0;
    }
  }
  return is_untouched;
}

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
 * Write a date and time, and compare what the function says and writes.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param size_t size
 *   The size to give to the function.
 * @param const char *expected
 *   The text it has to write, or NULL when it has to write nothing.
 *
 * @return int
 *   1 when the status and the buffer are right; otherwise 0.
 */
static int gives_text(const struct datetime *datetime, size_t size, const char *expected) {
  char text[TEXT_SIZE];
  fill_buffer(text, sizeof(text));
  int status = datetime_format(datetime, text, size);
  if (expected == NULL) {
    int untouched_after = buffer_is_untouched(text, sizeof(text));
    return (status == 1 && untouched_after == 1);
  }
  int is_same = (strcmp(text, expected) == 0);
  int rest_untouched = buffer_is_untouched(text + DATETIME_TEXT_SIZE, sizeof(text) - DATETIME_TEXT_SIZE);
  return (status == 0 && is_same == 1 && rest_untouched == 1);
}

/**
 * Check each row of the tables.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_rows(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(format_rows) / sizeof(format_rows[0]); i++) {
    int is_right = gives_text(&format_rows[i].datetime, DATETIME_TEXT_SIZE, format_rows[i].expected);
    failures += unit_test_report(SUBJECT, is_right, format_rows[i].name);
  }
  for (size_t i = 0; i < sizeof(refused_rows) / sizeof(refused_rows[0]); i++) {
    int is_refused = gives_text(&refused_rows[i].datetime, DATETIME_TEXT_SIZE, NULL);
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
 * Write a date and time, read the text back, and compare it with itself.
 *
 * @param const struct datetime *date
 *   The date and time.
 *
 * @return int
 *   1 when the way back gives it; otherwise 0.
 */
static int round_trips(const struct datetime *date) {
  char text[TEXT_SIZE];
  fill_buffer(text, sizeof(text));
  int status = datetime_format(date, text, sizeof(text));
  if (status != 0) {
    return 0;
  }
  struct datetime parsed = untouched;
  enum datetime_status parse_status = datetime_parse(text, TEXT_LENGTH, &parsed);
  int is_same = are_equal(&parsed, date);
  return (parse_status == DATETIME_OK && is_same == 1);
}

/**
 * Write every day of one month and read each text back.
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
 * Write every day from 0000-01-01 to 9999-12-31 and read each text back.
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
 * Write every minute of one day and read each text back.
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
 * Write every minute of a leap day and of a normal day and read each text back.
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
 * Give a NULL date, a NULL buffer and too-small buffers, and a larger buffer.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_and_small(void) {
  const struct datetime datetime = {2026, 12, 23, 9, 5};
  int is_null_refused = gives_text(NULL, DATETIME_TEXT_SIZE, NULL);
  int failures = unit_test_report(SUBJECT, is_null_refused, "a NULL date");
  int status = datetime_format(&datetime, NULL, DATETIME_TEXT_SIZE);
  int is_refused = (status == 1);
  failures += unit_test_report(SUBJECT, is_refused, "a NULL buffer");
  for (size_t i = 0; i < sizeof(small_sizes) / sizeof(small_sizes[0]); i++) {
    int is_small_refused = gives_text(&datetime, small_sizes[i], NULL);
    failures += unit_test_report(SUBJECT, is_small_refused, "a buffer that is too small");
  }
  int is_large_right = gives_text(&datetime, TEXT_SIZE, "2026-12-23T09:05");
  failures += unit_test_report(SUBJECT, is_large_right, "a buffer larger than DATETIME_TEXT_SIZE");
  return failures;
}

/** {@inheritdoc} */
int run_format_unit_tests(void) {
  int failures = check_rows();
  failures += check_every_day();
  failures += check_every_minute();
  failures += check_missing_and_small();
  return failures;
}
