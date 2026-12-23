#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../include/datetime.h"
#include "parse_unit_tests.h"
#include "report.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "datetime_parse()"

/**
 * The length of a right text.
 */
#define TEXT_LENGTH 16

/**
 * The room for a text that snprintf() writes: more than any int needs, so that a
 * wrong number can't be cut to a right one.
 */
#define TEXT_SIZE 80

/**
 * The first and the last year of the check that goes through every day.
 */
#define FIRST_YEAR 1896
#define LAST_YEAR 2104

/**
 * What a result holds before each call. It is no date, so a call that writes shows.
 */
static const struct datetime untouched = {-1, -2, -3, -4, -5};

/**
 * One text, and what it gives.
 */
struct parse_row {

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

  /**
   * The date and time of a right text; the untouched one of a wrong text.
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
 * The limits of each number, each with the first value that is refused.
 */
static const struct parse_row parse_rows[] = {
    {"2026-12-23T09:05", DATETIME_OK, {2026, 12, 23, 9, 5}, "each number is in its own place"},
    {"0000-01-01T00:00", DATETIME_OK, {0, 1, 1, 0, 0}, "the first year"},
    {"9999-12-31T23:59", DATETIME_OK, {9999, 12, 31, 23, 59}, "the last minute of the last year"},
    {"2026-01-10T10:10", DATETIME_OK, {2026, 1, 10, 10, 10}, "the first month"},
    {"2026-00-10T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "month 0"},
    {"2026-13-10T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "month 13"},
    {"2026-99-10T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "month 99"},
    {"2026-06-00T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "day 0"},
    {"2026-06-30T10:10", DATETIME_OK, {2026, 6, 30, 10, 10}, "June 30"},
    {"2026-06-31T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "June 31"},
    {"2026-07-32T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "July 32"},
    {"2026-06-10T23:10", DATETIME_OK, {2026, 6, 10, 23, 10}, "hour 23"},
    {"2026-06-10T24:00", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "hour 24"},
    {"2026-06-10T10:59", DATETIME_OK, {2026, 6, 10, 10, 59}, "minute 59"},
    {"2026-06-10T10:60", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "minute 60"},
    {"2024-02-29T10:10", DATETIME_OK, {2024, 2, 29, 10, 10}, "2024 is a leap year"},
    {"2024-02-30T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "February 30 in a leap year"},
    {"2023-02-29T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "2023 isn't a leap year"},
    {"2000-02-29T10:10", DATETIME_OK, {2000, 2, 29, 10, 10}, "2000 is a leap year"},
    {"1900-02-29T10:10", DATETIME_BAD_VALUE, {-1, -2, -3, -4, -5}, "1900 isn't a leap year"},
    {"2026-13-10 10:10", DATETIME_BAD_FORMAT, {-1, -2, -3, -4, -5}, "a wrong form is said before a wrong month"}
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
 * Read a text, and compare what the function says and writes.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param size_t length
 *   The length to give to the function.
 * @param enum datetime_status status
 *   What the function has to say.
 * @param const struct datetime *expected
 *   What the result has to hold afterwards.
 *
 * @return int
 *   1 when both are right; otherwise 0.
 */
static int gives(const char *text, size_t length, enum datetime_status status, const struct datetime *expected) {
  struct datetime result = untouched;
  enum datetime_status actual_status = datetime_parse(text, length, &result);
  int is_expected = are_equal(&result, expected);
  return (actual_status == status && is_expected == 1);
}

/**
 * Read each text of the table.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_rows(void) {
  int failures = 0;
  for (size_t i = 0; i < sizeof(parse_rows) / sizeof(parse_rows[0]); i++) {
    const struct parse_row *row = &parse_rows[i];
    size_t length = strlen(row->text);
    int is_right = gives(row->text, length, row->status, &row->expected);
    failures += report_check(SUBJECT, is_right, row->name);
  }
  return failures;
}

/**
 * Put every byte into every place of a right text, one at a time.
 *
 * A digit in the place of another one can make a day that doesn't exist, such as one
 * in month 91. So the check asks only whether the form is accepted.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_byte(void) {
  const char right_text[] = "1111-11-11T11:11";
  int wrong_count = 0;
  for (size_t place = 0; place < TEXT_LENGTH; place++) {
    int is_digit_place = (right_text[place] == '1');
    for (int byte = 0; byte <= UCHAR_MAX; byte++) {
      // A block of exactly 16 bytes: a read after it is found by the sanitizers.
      char text[TEXT_LENGTH];
      memcpy(text, right_text, TEXT_LENGTH);
      text[place] = (char)byte;
      int has_form = (text[place] == right_text[place]);
      if (is_digit_place == 1) {
        has_form = (byte >= '0' && byte <= '9');
      }
      struct datetime result = untouched;
      enum datetime_status status = datetime_parse(text, TEXT_LENGTH, &result);
      int is_accepted_form = (status != DATETIME_BAD_FORMAT);
      if (is_accepted_form != has_form) {
        printf("Byte %d in place %zu is wrong.\n", byte, place);
        wrong_count++;
      }
    }
  }
  return report_check(SUBJECT, (wrong_count == 0), "each of the 256 bytes in each of the 16 places");
}

/**
 * Read the first characters of a longer line, with every length up to its end.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_lengths(void) {
  const char line[] = "2026-12-23T09:05,2026-12-24T09:05";
  const struct datetime expected = {2026, 12, 23, 9, 5};
  int wrong_count = 0;
  for (size_t length = 0; length < sizeof(line); length++) {
    int is_right = 0;
    if (length == TEXT_LENGTH) {
      is_right = gives(line, length, DATETIME_OK, &expected);
    } else {
      is_right = gives(line, length, DATETIME_BAD_FORMAT, &untouched);
    }
    if (is_right == 0) {
      printf("Length %zu is wrong.\n", length);
      wrong_count++;
    }
  }
  int failures = report_check(SUBJECT, (wrong_count == 0), "only 16 characters are read, also out of a longer line");
  int is_refused = gives("", 0, DATETIME_BAD_FORMAT, &untouched);
  failures += report_check(SUBJECT, is_refused, "an empty text");
  is_refused = gives(line, SIZE_MAX, DATETIME_BAD_FORMAT, &untouched);
  failures += report_check(SUBJECT, is_refused, "the largest length");
  return failures;
}

/**
 * Give the length of a month between 1896 and 2104.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month, from 1 to 12.
 *
 * @return int
 *   The number of days.
 */
static int count_days(int year, int month) {
  const int lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  // In these years, 1900 and 2100 are the only fourth years without a February 29.
  int is_leap = (year % 4 == 0 && year != 1900 && year != 2100);
  if (month == 2 && is_leap == 1) {
    return 29;
  }
  return lengths[month - 1];
}

/**
 * Read the days of one month, and the day after its last one.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month.
 *
 * @return int
 *   The number of days that gave something wrong.
 */
static int check_month(int year, int month) {
  int wrong_count = 0;
  int month_length = count_days(year, month);
  for (int day = 1; day <= month_length + 1; day++) {
    char text[TEXT_SIZE];
    int length = snprintf(text, sizeof(text), "%04d-%02d-%02dT12:34", year, month, day);
    const struct datetime expected = {year, month, day, 12, 34};
    int is_right = 0;
    if (day <= month_length) {
      is_right = gives(text, (size_t)length, DATETIME_OK, &expected);
    } else {
      is_right = gives(text, (size_t)length, DATETIME_BAD_VALUE, &untouched);
    }
    if (is_right == 0) {
      printf("%s is wrong.\n", text);
      wrong_count++;
    }
  }
  return wrong_count;
}

/**
 * Read every day from 1896-01-01 to 2104-12-31, and the day after each month.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_day(void) {
  int wrong_count = 0;
  for (int year = FIRST_YEAR; year <= LAST_YEAR; year++) {
    for (int month = 1; month <= 12; month++) {
      wrong_count += check_month(year, month);
    }
  }
  return report_check(SUBJECT, (wrong_count == 0), "every day from 1896 to 2104, and none after a month's last one");
}

/**
 * Give a NULL text and a NULL result.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_arguments(void) {
  int is_refused = gives(NULL, TEXT_LENGTH, DATETIME_BAD_FORMAT, &untouched);
  int failures = report_check(SUBJECT, is_refused, "a NULL text");
  enum datetime_status status = datetime_parse("2026-12-23T09:05", TEXT_LENGTH, NULL);
  failures += report_check(SUBJECT, (status == DATETIME_BAD_FORMAT), "a NULL result");
  return failures;
}

/** {@inheritdoc} */
int run_parse_unit_tests(void) {
  int failures = check_rows();
  failures += check_every_byte();
  failures += check_lengths();
  failures += check_every_day();
  failures += check_missing_arguments();
  return failures;
}
