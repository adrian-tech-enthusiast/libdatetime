/**
 * @file datetime.h
 * @brief Read a date and time.
 */
#ifndef DATETIME_H
#define DATETIME_H

#include <stddef.h>

/**
 * A date and time of the Gregorian calendar, without a time zone.
 */
struct datetime {

  /**
   * The year, such as 2026.
   *
   * @var int year.
   */
  int year;

  /**
   * The month, from 1 to 12.
   *
   * @var int month.
   */
  int month;

  /**
   * The day, from 1 to the length of the month.
   *
   * @var int day.
   */
  int day;

  /**
   * The hour, from 0 to 23.
   *
   * @var int hour.
   */
  int hour;

  /**
   * The minute, from 0 to 59.
   *
   * @var int minute.
   */
  int minute;
};

/**
 * What datetime_parse() found.
 */
enum datetime_status {

  /**
   * A date and time.
   */
  DATETIME_OK,

  /**
   * A text of another form, such as "2026-1-5".
   */
  DATETIME_BAD_FORMAT,

  /**
   * A text of the right form for a day or a time that doesn't exist, such as
   * "2026-02-30T10:00".
   */
  DATETIME_BAD_VALUE
};

/**
 * Read a date and time that is written as YYYY-MM-DDThh:mm, such as
 * "2026-12-23T09:05": the short form of ISO 8601.
 *
 * The text has 16 characters: digits, and "-", "T" and ":" in their places.
 * Nothing may stand before or after them. The years go from 0000 to 9999, and a
 * leap year is one of the Gregorian calendar in all of them: 2000 is one, and
 * 1900 isn't.
 *
 * @param const char *text
 *   The text. It needs no zero byte at its end, so it can be a part of a longer
 *   line.
 * @param size_t length
 *   The length of the text.
 * @param struct datetime *datetime_out
 *   Receives the date and time, on success only.
 *
 * @return enum datetime_status
 *   DATETIME_OK on success. DATETIME_BAD_FORMAT when the text has another form,
 *   or a pointer is NULL. DATETIME_BAD_VALUE when the form is right, and there is
 *   no such day or time.
 */
enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out);

#endif // DATETIME_H
