/**
 * @file datetime.c
 * @brief Read and write a date and time, and turn it into days and back.
 */
#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>
#include "../include/datetime.h"

_Static_assert(INT_MAX >= 2147483647, "libdatetime needs an int of 32 bits: it counts the days of 10,000 years in one");

/**
 * The form of a text. A 0 stands for any digit, and every other character for
 * itself.
 */
static const char text_form[] = "0000-00-00T00:00";

_Static_assert(sizeof(text_form) == DATETIME_TEXT_SIZE, "DATETIME_TEXT_SIZE has to be the size of the form");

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
#define MINUTES_PER_DAY 1440

/**
 * The days from 1970-01-01 to the first day, 0000-01-01, and to the last one, 9999-12-31.
 */
#define FIRST_DAY (-719528)
#define LAST_DAY 2932896

/**
 * The calendar repeats after 400 years, and these are their days.
 */
#define CYCLE_YEARS 400
#define CYCLE_DAYS 146097

_Static_assert(LAST_DAY == FIRST_DAY + 25 * CYCLE_DAYS - 1, "the years 0000 to 9999 are 25 cycles");

/**
 * The days from March 1 of the year -400 to 1970-01-01. The cycles are counted from there, one
 * before the year 0, so that no number of a cycle, a year or a day is below 0.
 */
#define DAYS_BEFORE_1970 865565

_Static_assert(DAYS_BEFORE_1970 == CYCLE_DAYS - (31 + 29) - FIRST_DAY, "January and February 0000 belong to the cycle before");

/**
 * The days of four years without the leap day at their end, and of 100 years without the one that
 * only the last century of a cycle has; and the last day of a cycle, counted from 0.
 */
#define DAYS_OF_FOUR_YEARS 1460
#define DAYS_OF_A_CENTURY 36524
#define LAST_DAY_OF_CYCLE 146096

_Static_assert(LAST_DAY_OF_CYCLE == CYCLE_DAYS - 1, "the days of a cycle are counted from 0");

/**
 * Tell whether a character is one that the form has in its place.
 *
 * @param char character
 *   The character of the text.
 * @param char form
 *   The character of the form.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int has_right_form(char character, char form) {
  if (form == '0') {
    return character >= '0' && character <= '9';
  }
  return character == form;
}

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
    if (!has_right_form(text[i], text_form[i])) {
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
 * Read the five numbers of a text.
 *
 * @param const char *text
 *   The text, in the right form.
 *
 * @return struct datetime
 *   The numbers. There may be no such day or time.
 */
static struct datetime read_datetime(const char *text) {
  struct datetime datetime;
  datetime.year = read_number(text, YEAR_START, YEAR_DIGITS);
  datetime.month = read_number(text, MONTH_START, SHORT_DIGITS);
  datetime.day = read_number(text, DAY_START, SHORT_DIGITS);
  datetime.hour = read_number(text, HOUR_START, SHORT_DIGITS);
  datetime.minute = read_number(text, MINUTE_START, SHORT_DIGITS);
  return datetime;
}

/**
 * Write a number into some places of a text, with zeros in front of it.
 *
 * @param char *text
 *   The text.
 * @param size_t start
 *   The place of the first digit.
 * @param size_t digit_count
 *   The number of digits.
 * @param int number
 *   The number: not below 0, and with no more digits than that.
 */
static void write_number(char *text, size_t start, size_t digit_count, int number) {
  int rest = number;
  for (size_t i = digit_count; i > 0; i--) {
    text[start + i - 1] = (char)('0' + rest % 10);
    rest /= 10;
  }
}

/**
 * Write a date and time in the form, with a zero byte at its end.
 *
 * @param char *text
 *   Receives the text: DATETIME_TEXT_SIZE bytes.
 * @param const struct datetime *datetime
 *   The date and time: one that exists.
 */
static void write_datetime(char *text, const struct datetime *datetime) {
  memcpy(text, text_form, sizeof(text_form));
  write_number(text, YEAR_START, YEAR_DIGITS, datetime->year);
  write_number(text, MONTH_START, SHORT_DIGITS, datetime->month);
  write_number(text, DAY_START, SHORT_DIGITS, datetime->day);
  write_number(text, HOUR_START, SHORT_DIGITS, datetime->hour);
  write_number(text, MINUTE_START, SHORT_DIGITS, datetime->minute);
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
 * Tell whether a number is inside its limits.
 *
 * @param int number
 *   The number.
 * @param int first
 *   The smallest one that is allowed.
 * @param int last
 *   The largest one that is allowed.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_between(int number, int first, int last) {
  return number >= first && number <= last;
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
 * @return int
 *   1 when there is such a day from 0000-01-01 to 9999-12-31; otherwise 0.
 */
static int is_real_day(int year, int month, int day) {
  if (!is_between(year, 0, LAST_YEAR) || !is_between(month, 1, LAST_MONTH)) {
    return 0;
  }
  int month_length = get_month_length(year, month);
  return is_between(day, 1, month_length);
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
  if (!is_real_day(datetime->year, datetime->month, datetime->day)) {
    return 0;
  }
  return is_between(datetime->hour, 0, LAST_HOUR) && is_between(datetime->minute, 0, LAST_MINUTE);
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
  int march_month = month - 3;
  // January and February are the last two months of the year before.
  if (month <= FEBRUARY) {
    march_year--;
    march_month += 12;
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
 * Without the leap days before it, each year has 365 days. A year begins in March, so its leap day
 * is its last one, and each division counts those that are over.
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
  struct datetime date = {0, 0, 0, 0, 0};
  date.year = (cycle - 1) * CYCLE_YEARS + year_of_cycle;
  date.month = march_month + 3;
  date.day = day_of_year - count_days_before_month(march_month) + 1;
  // January and February are the last two months of the year before.
  if (date.month > LAST_MONTH) {
    date.year++;
    date.month -= 12;
  }
  return date;
}

/**
 * Turn days into minutes, rounded to the nearest one.
 *
 * @param double days
 *   The days: any number, also NaN and infinity.
 *
 * @return double
 *   The minutes, a whole number. A tie goes to the later minute. NaN and infinity stay no finite
 *   number, and days whose minutes no double holds become infinity.
 */
static double round_to_minute(double days) {
  double minutes = days * MINUTES_PER_DAY;
  double whole_minutes = floor(minutes);
  // The part behind the whole minutes is compared, because adding 0.5 would send the number just
  // below a half to the later minute too.
  double part_of_minute = minutes - whole_minutes;
  return (part_of_minute >= 0.5) ? whole_minutes + 1.0 : whole_minutes;
}

/**
 * Tell whether a minute is one of the years 0000 to 9999.
 *
 * @param double minutes
 *   The minutes since 1970-01-01T00:00, also NaN and infinity.
 *
 * @return int
 *   1 when it is from 0000-01-01T00:00 to 9999-12-31T23:59; otherwise 0.
 */
static int is_in_range(double minutes) {
  double first_minute = (double)FIRST_DAY * MINUTES_PER_DAY;
  double end_minute = (LAST_DAY + 1.0) * MINUTES_PER_DAY;
  return minutes >= first_minute && minutes < end_minute;
}

/**
 * Turn minutes into a date and time.
 *
 * @param double minutes
 *   The minutes since 1970-01-01T00:00: a whole number inside the range.
 *
 * @return struct datetime
 *   The date and time.
 */
static struct datetime split_minutes(double minutes) {
  // Counted from the first day, no minute is below 0, and both divisions round down.
  int64_t minute_count = (int64_t)minutes - (int64_t)FIRST_DAY * MINUTES_PER_DAY;
  int day_count = (int)(minute_count / MINUTES_PER_DAY);
  int minute_of_day = (int)(minute_count % MINUTES_PER_DAY);
  struct datetime datetime = date_from_whole_days(FIRST_DAY + day_count);
  datetime.hour = minute_of_day / MINUTES_PER_HOUR;
  datetime.minute = minute_of_day % MINUTES_PER_HOUR;
  return datetime;
}

/** {@inheritdoc} */
enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out) {
  if (text == NULL || datetime_out == NULL) {
    return DATETIME_BAD_FORMAT;
  }
  if (!has_text_form(text, length)) {
    return DATETIME_BAD_FORMAT;
  }
  struct datetime datetime = read_datetime(text);
  if (!is_real(&datetime)) {
    return DATETIME_BAD_VALUE;
  }
  *datetime_out = datetime;
  return DATETIME_OK;
}

/** {@inheritdoc} */
int datetime_to_days(const struct datetime *datetime, double *days_out) {
  if (datetime == NULL || days_out == NULL) {
    return 1;
  }
  if (!is_real(datetime)) {
    return 1;
  }
  int whole_days = count_whole_days(datetime->year, datetime->month, datetime->day);
  int minute_of_day = MINUTES_PER_HOUR * datetime->hour + datetime->minute;
  *days_out = whole_days + (double)minute_of_day / MINUTES_PER_DAY;
  return 0;
}

/** {@inheritdoc} */
int datetime_from_days(double days, struct datetime *datetime_out) {
  if (datetime_out == NULL) {
    return 1;
  }
  double minutes = round_to_minute(days);
  if (!is_in_range(minutes)) {
    return 1;
  }
  *datetime_out = split_minutes(minutes);
  return 0;
}

/** {@inheritdoc} */
int datetime_format(const struct datetime *datetime, char *text_out, size_t size) {
  if (datetime == NULL || text_out == NULL || size < DATETIME_TEXT_SIZE) {
    return 1;
  }
  // The text may stand in the memory of the date, and its first bytes replace the numbers then.
  struct datetime numbers = *datetime;
  if (!is_real(&numbers)) {
    return 1;
  }
  write_datetime(text_out, &numbers);
  return 0;
}
