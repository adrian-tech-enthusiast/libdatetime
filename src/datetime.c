#include <limits.h>
#include "../include/datetime.h"

_Static_assert(INT_MAX >= 2147483647, "libdatetime needs an int of 32 bits: it counts the days of 10,000 years in one");

/**
 * The form of a text. A 0 stands for any digit, and every other character for
 * itself.
 */
static const char text_form[] = "0000-00-00T00:00";

/**
 * The number of characters in the form, without the zero byte at its end.
 */
#define TEXT_LENGTH (sizeof(text_form) - 1)

/**
 * Where each number begins in the form.
 */
#define YEAR_START 0
#define MONTH_START 5
#define DAY_START 8
#define HOUR_START 11
#define MINUTE_START 14

/**
 * The number of digits of a year, and of each of the other numbers.
 */
#define YEAR_DIGITS 4
#define SHORT_DIGITS 2

/**
 * The limits of the numbers. The last day depends on the month.
 */
#define LAST_YEAR 9999
#define LAST_MONTH 12
#define LAST_HOUR 23
#define LAST_MINUTE 59

/**
 * February, and its length in a leap year.
 */
#define FEBRUARY 2
#define LEAP_FEBRUARY_LENGTH 29

/**
 * The number of minutes in an hour and in a day.
 */
#define MINUTES_PER_HOUR 60
#define MINUTES_PER_DAY 1440.0

/**
 * The calendar repeats after 400 years, and these are their days.
 */
#define CYCLE_YEARS 400
#define CYCLE_DAYS 146097

/**
 * The days from 0000-03-01 to 1970-01-01.
 */
#define DAYS_BEFORE_1970 719468

/**
 * Tell whether a text has the form of a date and time.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The length of the text.
 *
 * @return int
 *   1 when each character is one that the form has in its place; otherwise 0.
 */
static int has_text_form(const char *text, size_t length) {
  if (length != TEXT_LENGTH) {
    return 0;
  }
  for (size_t i = 0; i < TEXT_LENGTH; i++) {
    int is_right = (text[i] == text_form[i]);
    if (text_form[i] == '0') {
      is_right = (text[i] >= '0' && text[i] <= '9');
    }
    if (is_right == 0) {
      return 0;
    }
  }
  return 1;
}

/**
 * Read the number that some digits of a text write.
 *
 * @param const char *text
 *   The text.
 * @param size_t start
 *   The place of the first digit.
 * @param size_t digit_count
 *   The number of digits: at most 4, so that every int holds the number.
 *
 * @return int
 *   The number.
 */
static int read_number(const char *text, size_t start, size_t digit_count) {
  int number = 0;
  for (size_t i = 0; i < digit_count; i++) {
    number = 10 * number + (text[start + i] - '0');
  }
  return number;
}

/**
 * Tell whether a year is a leap year of the Gregorian calendar.
 *
 * @param int year
 *   The year.
 *
 * @return int
 *   1 for a leap year; otherwise 0.
 */
static int is_leap_year(int year) {
  // Every fourth year is one, but for the full centuries. Of those, only every
  // fourth is one.
  if (year % 100 == 0) {
    return (year % 400 == 0);
  }
  return (year % 4 == 0);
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
  int is_leap = is_leap_year(year);
  if (month == FEBRUARY && is_leap == 1) {
    return LEAP_FEBRUARY_LENGTH;
  }
  return month_lengths[month - 1];
}

/**
 * Tell whether a date and time exists.
 *
 * @param const struct datetime *datetime
 *   The date and time, with any numbers.
 *
 * @return int
 *   1 when there is such a day and such a time; otherwise 0.
 */
static int is_real(const struct datetime *datetime) {
  if (datetime->year < 0 || datetime->year > LAST_YEAR) {
    return 0;
  }
  if (datetime->month < 1 || datetime->month > LAST_MONTH) {
    return 0;
  }
  int month_length = get_month_length(datetime->year, datetime->month);
  if (datetime->day < 1 || datetime->day > month_length) {
    return 0;
  }
  if (datetime->hour < 0 || datetime->hour > LAST_HOUR) {
    return 0;
  }
  return (datetime->minute >= 0 && datetime->minute <= LAST_MINUTE);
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
  // January and February are the last two months of the year before. One cycle is
  // added here and taken away at the end, so that no year is below 0.
  int march_year = year + CYCLE_YEARS;
  int march_month = month - 3;
  if (month <= FEBRUARY) {
    march_year--;
    march_month = month + 9;
  }
  int cycle = march_year / CYCLE_YEARS;
  int year_of_cycle = march_year % CYCLE_YEARS;
  // The five months from March to July have 153 days, and so have the five after them.
  // The division spreads their 31 and 30 days as the calendar does.
  int day_of_year = (153 * march_month + 2) / 5 + day - 1;
  int leap_days = year_of_cycle / 4 - year_of_cycle / 100;
  int day_of_cycle = 365 * year_of_cycle + leap_days + day_of_year;
  return (cycle - 1) * CYCLE_DAYS + day_of_cycle - DAYS_BEFORE_1970;
}

/** {@inheritdoc} */
enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out) {
  if (text == NULL || datetime_out == NULL) {
    return DATETIME_BAD_FORMAT;
  }
  int is_formed = has_text_form(text, length);
  if (is_formed == 0) {
    return DATETIME_BAD_FORMAT;
  }
  struct datetime datetime;
  datetime.year = read_number(text, YEAR_START, YEAR_DIGITS);
  datetime.month = read_number(text, MONTH_START, SHORT_DIGITS);
  datetime.day = read_number(text, DAY_START, SHORT_DIGITS);
  datetime.hour = read_number(text, HOUR_START, SHORT_DIGITS);
  datetime.minute = read_number(text, MINUTE_START, SHORT_DIGITS);
  int exists = is_real(&datetime);
  if (exists == 0) {
    return DATETIME_BAD_VALUE;
  }
  // The caller's result changes only here, when nothing can fail any more.
  *datetime_out = datetime;
  return DATETIME_OK;
}

/** {@inheritdoc} */
int datetime_to_days(const struct datetime *datetime, double *days_out) {
  if (datetime == NULL || days_out == NULL) {
    return 1;
  }
  int exists = is_real(datetime);
  if (exists == 0) {
    return 1;
  }
  int whole_days = count_whole_days(datetime->year, datetime->month, datetime->day);
  int minutes = MINUTES_PER_HOUR * datetime->hour + datetime->minute;
  *days_out = whole_days + minutes / MINUTES_PER_DAY;
  return 0;
}
