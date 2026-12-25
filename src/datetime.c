#include <limits.h>
#include <math.h>
#include <stdint.h>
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
 * The whole days of the first and the last day.
 */
#define FIRST_DAY_DAYS (-719528)
#define LAST_DAY_DAYS 2932896

/**
 * The minutes in a day, as a whole number.
 */
#define MINUTES_IN_DAY 1440

/**
 * Wide bounds on the days, used before rounding: they keep days * 1440 inside
 * an int64_t, and the rounded minute is checked against the exact range.
 */
#define EARLIEST_DAYS (-719529.0)
#define LATEST_DAYS 2932897.0

/**
 * The divisions of civil_from_days(): the days of four years, of a century,
 * the last day of a cycle, and of one year.
 */
#define DAYS_OF_FOUR_YEARS 1460
#define DAYS_OF_A_CENTURY 36524
#define LAST_DAY_OF_CYCLE 146096
#define DAYS_OF_A_YEAR 365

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

/**
 * Divide two whole numbers, rounding towards negative infinity.
 *
 * @param int64_t value
 *   The number to divide.
 * @param int64_t divisor
 *   The number to divide by: above 0.
 *
 * @return int64_t
 *   The quotient, rounded down.
 */
static int64_t floor_divide(int64_t value, int64_t divisor) {
  int64_t quotient = value / divisor;
  int64_t remainder = value % divisor;
  if (remainder < 0) {
    quotient--;
  }
  return quotient;
}

/**
 * Turn whole days back into a date, at midnight.
 *
 * This is civil_from_days() by Howard Hinnant, in whole numbers:
 * https://howardhinnant.github.io/date_algorithms.html. It lets each year begin in
 * March, so that a February 29 is the last day of its year.
 *
 * @param int whole_days
 *   The days from 1970-01-01, inside the range of struct datetime.
 *
 * @return struct datetime
 *   The date, with hour and minute 0.
 */
static struct datetime date_from_whole_days(int whole_days) {
  // The shift puts 0000-03-01 at 0; it can still be below 0 before 1970, so
  // the division is rounded down, not towards 0.
  int64_t shifted_days = (int64_t)whole_days + DAYS_BEFORE_1970;
  int64_t era = floor_divide(shifted_days, CYCLE_DAYS);
  int64_t day_of_era = shifted_days - era * CYCLE_DAYS;
  int64_t year_of_era = (day_of_era - day_of_era / DAYS_OF_FOUR_YEARS + day_of_era / DAYS_OF_A_CENTURY - day_of_era / LAST_DAY_OF_CYCLE) / DAYS_OF_A_YEAR;
  int64_t year = year_of_era + era * CYCLE_YEARS;
  int64_t day_of_year = day_of_era - (DAYS_OF_A_YEAR * year_of_era + year_of_era / 4 - year_of_era / 100);
  // The way back of count_whole_days(): five months from March on have 153 days, and
  // month 0 is March.
  int64_t month_prime = (5 * day_of_year + 2) / 153;
  int64_t day = day_of_year - (153 * month_prime + 2) / 5 + 1;
  int64_t month = month_prime + (month_prime < 10 ? 3 : -9);
  if (month <= FEBRUARY) {
    year++;
  }
  struct datetime date = {0, 0, 0, 0, 0};
  date.year = (int)year;
  date.month = (int)month;
  date.day = (int)day;
  return date;
}

/**
 * Tell whether a minute since 1970-01-01T00:00 is inside the range.
 *
 * @param int64_t total_minutes
 *   The minutes, counted from 1970-01-01T00:00.
 *
 * @return int
 *   1 when it is from 0000-01-01T00:00 to 9999-12-31T23:59; otherwise 0.
 */
static int minute_is_in_range(int64_t total_minutes) {
  int64_t first_minute = (int64_t)FIRST_DAY_DAYS * MINUTES_IN_DAY;
  int64_t last_minute = (int64_t)LAST_DAY_DAYS * MINUTES_IN_DAY + MINUTES_IN_DAY - 1;
  return (total_minutes >= first_minute && total_minutes <= last_minute);
}

/**
 * Write a number, padded with zeros, into some places of a text.
 *
 * @param char *text
 *   The text.
 * @param size_t start
 *   The place of the first digit.
 * @param int value
 *   The number: not below 0, and it fits in digit_count digits.
 * @param size_t digit_count
 *   The number of digits.
 */
static void write_number(char *text, size_t start, int value, size_t digit_count) {
  int divisor = 1;
  for (size_t i = 1; i < digit_count; i++) {
    divisor *= 10;
  }
  for (size_t place = 0; place < digit_count; place++) {
    int digit = (value / divisor) % 10;
    text[start + place] = (char)('0' + digit);
    divisor /= 10;
  }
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

/** {@inheritdoc} */
int datetime_from_days(double days, struct datetime *datetime_out) {
  if (datetime_out == NULL) {
    return 1;
  }
  if (!isfinite(days)) {
    return 1;
  }
  if (days < EARLIEST_DAYS || days > LATEST_DAYS) {
    return 1;
  }
  // Round to the nearest minute. The part behind the whole minutes is compared, because
  // adding 0.5 would send the number just below a half to the later minute too. A tie
  // goes to the later minute, and a time that rounds to 24:00 to the next day.
  double minutes_real = days * MINUTES_PER_DAY;
  double rounded_minutes = floor(minutes_real);
  double part_of_minute = minutes_real - rounded_minutes;
  if (part_of_minute >= 0.5) {
    rounded_minutes += 1.0;
  }
  int64_t total_minutes = (int64_t)rounded_minutes;
  if (minute_is_in_range(total_minutes) == 0) {
    return 1;
  }
  int64_t whole_days = floor_divide(total_minutes, (int64_t)MINUTES_IN_DAY);
  int minute_of_day = (int)(total_minutes - whole_days * (int64_t)MINUTES_IN_DAY);
  struct datetime date = date_from_whole_days((int)whole_days);
  date.hour = minute_of_day / MINUTES_PER_HOUR;
  date.minute = minute_of_day % MINUTES_PER_HOUR;
  // The caller's result changes only here, when nothing can fail any more.
  *datetime_out = date;
  return 0;
}

/** {@inheritdoc} */
int datetime_format(const struct datetime *datetime, char *text_out, size_t size) {
  if (datetime == NULL || text_out == NULL) {
    return 1;
  }
  if (size < DATETIME_TEXT_SIZE) {
    return 1;
  }
  int exists = is_real(datetime);
  if (exists == 0) {
    return 1;
  }
  // Every check has passed, so writing now cannot fail and changes nothing
  // on a refusal: the checks above return before any byte is written.
  write_number(text_out, YEAR_START, datetime->year, YEAR_DIGITS);
  text_out[YEAR_START + YEAR_DIGITS] = '-';
  write_number(text_out, MONTH_START, datetime->month, SHORT_DIGITS);
  text_out[MONTH_START + SHORT_DIGITS] = '-';
  write_number(text_out, DAY_START, datetime->day, SHORT_DIGITS);
  text_out[DAY_START + SHORT_DIGITS] = 'T';
  write_number(text_out, HOUR_START, datetime->hour, SHORT_DIGITS);
  text_out[HOUR_START + SHORT_DIGITS] = ':';
  write_number(text_out, MINUTE_START, datetime->minute, SHORT_DIGITS);
  text_out[TEXT_LENGTH] = '\0';
  return 0;
}
