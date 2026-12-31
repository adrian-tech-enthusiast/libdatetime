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
 * @file datetime_text.c
 * @brief A date and time as a text, and back.
 *
 * There is one form. A text is compared with it before a number is read, and is written by putting
 * the numbers into it.
 */

#include <stdbool.h>
#include <string.h>
#include "../include/datetime.h"
#include "datetime_calendar.h"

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
 * Tell whether a character is one that the form has in its place.
 *
 * @param char character
 *   The character of the text.
 * @param char form
 *   The character of the form.
 *
 * @return bool
 *   true when it is.
 */
static bool has_right_form(char character, char form) {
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
 * @return bool
 *   true when each character is one that the form has in its place.
 */
static bool has_text_form(const char *text, size_t length) {
  if (length != TEXT_LENGTH) {
    return false;
  }
  for (size_t i = 0; i < TEXT_LENGTH; i++) {
    if (!has_right_form(text[i], text_form[i])) {
      return false;
    }
  }
  return true;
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
  struct datetime datetime = {
    .year = read_number(text, YEAR_START, YEAR_DIGITS),
    .month = read_number(text, MONTH_START, SHORT_DIGITS),
    .day = read_number(text, DAY_START, SHORT_DIGITS),
    .hour = read_number(text, HOUR_START, SHORT_DIGITS),
    .minute = read_number(text, MINUTE_START, SHORT_DIGITS),
  };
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
 * Read a text as a date and time.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The length of the text.
 * @param struct datetime *datetime_out
 *   Receives the five numbers when the text has the right form.
 *
 * @return enum datetime_status
 *   DATETIME_OK, DATETIME_WRONG_FORM or DATETIME_NO_SUCH_TIME.
 */
static enum datetime_status read_text(const char *text, size_t length, struct datetime *datetime_out) {
  if (!has_text_form(text, length)) {
    return DATETIME_WRONG_FORM;
  }
  *datetime_out = read_datetime(text);
  return datetime_internal_is_real(datetime_out) ? DATETIME_OK : DATETIME_NO_SUCH_TIME;
}

/** {@inheritdoc} */
enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out) {
  if (datetime_out == NULL) {
    return DATETIME_BAD_ARGUMENT;
  }

  // The result may stand in the memory of the text, so the text is read before anything is written.
  struct datetime datetime = {.month = 0};
  enum datetime_status status = DATETIME_BAD_ARGUMENT;
  if (text != NULL) {
    status = read_text(text, length, &datetime);
  }
  *datetime_out = (status == DATETIME_OK) ? datetime : (struct datetime){.month = 0};
  return status;
}

/** {@inheritdoc} */
enum datetime_status datetime_format(const struct datetime *datetime, char *text_out, size_t size) {
  if (datetime == NULL || text_out == NULL || size < DATETIME_TEXT_SIZE) {
    return DATETIME_BAD_ARGUMENT;
  }

  // The text may stand in the memory of the date. So the date is copied before the first byte is
  // written.
  struct datetime numbers = *datetime;
  if (!datetime_internal_is_real(&numbers)) {
    return DATETIME_NO_SUCH_TIME;
  }
  write_datetime(text_out, &numbers);
  return DATETIME_OK;
}
