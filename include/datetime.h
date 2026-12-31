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
 * @file datetime.h
 * @brief Read and write a date and time, and turn it into days and back.
 *
 * A program reads a date and time out of a text, counts with it in whole minutes or in days, turns
 * the result back into a date and time, and writes that as a text.
 *
 * What holds for all functions:
 *
 * - They keep nothing between two calls, ask for no memory and print nothing. So several threads
 *   can use them at the same time.
 * - Each one says how it ended: datetime_status_codes.h has every answer.
 * - After a refusal, a text stays as it was. The days become NaN, the minutes 0, and a date and
 *   time gets the month 0, which every function refuses. So no program goes on with the result from
 *   before.
 * - The result may stand in the memory of the date or of the text that a function reads: it has
 *   read everything before it writes.
 *
 * @see datetime_clock.h
 *   The time now, and a stopwatch.
 *
 * @see https://www.iso.org/standard/70907.html
 *   ISO 8601-1:2019, Date and time: Representations for information interchange,
 *   Part 1: Basic rules.
 * @see https://howardhinnant.github.io/date_algorithms.html
 *   Howard Hinnant, chrono-Compatible Low-Level Date Algorithms.
 */

#ifndef DATETIME_H
#define DATETIME_H

#include <stddef.h>
#include <stdint.h>
#include "datetime_status_codes.h"

/**
 * A date and time of the Gregorian calendar, without a time zone.
 *
 * It is the Gregorian calendar in all years, as in ISO 8601. History books use the Julian one for
 * the days before 1582-10-15, and for later ones too in some countries. So the same three numbers
 * can be another day there: from October 4 to October 15 of 1582, it is 11 days here, and it was
 * one in Rome.
 */
struct datetime {

  /**
   * The year, from 0 to 9999.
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
 * The bytes of a text written by datetime_format(): its 16 characters and a
 * zero byte at its end.
 */
#define DATETIME_TEXT_SIZE 17

/**
 * Read a date and time that is written as YYYY-MM-DDThh:mm, such as
 * "2026-12-23T09:05": one form of ISO 8601, without seconds and without a time zone.
 * RFC 3339 asks for both in section 5.6, so this is no timestamp of the internet.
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
 *   Receives the date and time.
 *
 * @return enum datetime_status
 *   DATETIME_OK; DATETIME_WRONG_FORM when the text has another form; DATETIME_NO_SUCH_TIME when the
 *   form is right, and there is no such day or time; or DATETIME_BAD_ARGUMENT.
 */
enum datetime_status datetime_parse(const char *text, size_t length, struct datetime *datetime_out);

/**
 * Count the days from 1970-01-01T00:00 to a date and time, with the time as a
 * fraction of the day: 1970-01-02T06:00 gives 1.25, and 1969-12-31T12:00 gives -0.5.
 *
 * There is no time zone and no daylight saving time in it: each day has 24 hours, and the same
 * date and time gives the same number wherever the computer is. So the difference of two
 * results is the time between them, in days, and a later minute always gives a larger number.
 *
 * Most times are no exact fraction of a day, such as 00:10. They are rounded once, to the nearest
 * double. So two differences of ten minutes can differ in their last digit: a program that compares
 * differences takes datetime_minutes_between(), which is exact. datetime_from_days() gives the
 * right minute back for every date and time.
 *
 * The whole days follow days_from_civil() of Howard Hinnant's algorithms.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param double *days_out
 *   Receives the days.
 *
 * @return enum datetime_status
 *   DATETIME_OK; DATETIME_NO_SUCH_TIME when a number is outside of the limits that struct datetime
 *   names; or DATETIME_BAD_ARGUMENT.
 */
enum datetime_status datetime_to_days(const struct datetime *datetime, double *days_out);

/**
 * Read a date and time as the days from 1970-01-01T00:00: datetime_parse() and datetime_to_days()
 * in one call.
 *
 * @param const char *text
 *   The text, as datetime_parse() reads it.
 * @param size_t length
 *   The length of the text.
 * @param double *days_out
 *   Receives the days.
 *
 * @return enum datetime_status
 *   As datetime_parse().
 */
enum datetime_status datetime_text_to_days(const char *text, size_t length, double *days_out);

/**
 * Turn days back into a date and time: the way back of datetime_to_days().
 *
 * The days are counted from 1970-01-01T00:00, with the time as a fraction of
 * the day, and are rounded to the nearest minute: a time that rounds up to 24:00
 * is 00:00 of the next day. A number in the middle of two minutes goes to the
 * later one, and the nearest double below the middle can do so too.
 *
 * The whole days follow civil_from_days() of Howard Hinnant's algorithms, in
 * whole numbers.
 *
 * @param double days
 *   The days since 1970-01-01T00:00.
 * @param struct datetime *datetime_out
 *   Receives the date and time.
 *
 * @return enum datetime_status
 *   DATETIME_OK; DATETIME_NOT_FINITE when the number is NaN or infinite; DATETIME_TOO_LARGE when it
 *   rounds to a minute before 0000-01-01T00:00 or after 9999-12-31T23:59; or DATETIME_BAD_ARGUMENT.
 */
enum datetime_status datetime_from_days(double days, struct datetime *datetime_out);

/**
 * Count the minutes from one date and time to another one.
 *
 * The number is exact, so two of them can be compared with ==. Each day has 1440 minutes: there is
 * no time zone and no daylight saving time in it.
 *
 * @param const struct datetime *start
 *   The one from which the minutes are counted.
 * @param const struct datetime *end
 *   The other one.
 * @param int64_t *minutes_out
 *   Receives the minutes. They are negative when the end is before the start.
 *
 * @return enum datetime_status
 *   DATETIME_OK, DATETIME_NO_SUCH_TIME or DATETIME_BAD_ARGUMENT.
 */
enum datetime_status datetime_minutes_between(const struct datetime *start, const struct datetime *end, int64_t *minutes_out);

/**
 * Give the date and time that is some minutes later.
 *
 * It is the way back of datetime_minutes_between(): the start and the minutes give the end.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param int64_t minutes
 *   How many minutes later. A negative number gives an earlier time.
 * @param struct datetime *datetime_out
 *   Receives the result. It may be the date and time itself.
 *
 * @return enum datetime_status
 *   DATETIME_OK; DATETIME_NO_SUCH_TIME; DATETIME_TOO_LARGE when the result is before
 *   0000-01-01T00:00 or after 9999-12-31T23:59; or DATETIME_BAD_ARGUMENT.
 */
enum datetime_status datetime_add_minutes(const struct datetime *datetime, int64_t minutes, struct datetime *datetime_out);

/**
 * Write a date and time as the text that datetime_parse() reads,
 * "2026-12-23T09:05", with a zero byte at its end.
 *
 * The text is 16 characters, so the buffer needs DATETIME_TEXT_SIZE bytes.
 *
 * @param const struct datetime *datetime
 *   The date and time.
 * @param char *text_out
 *   Receives the text, on success only.
 * @param size_t size
 *   The number of bytes of room in text_out: at least DATETIME_TEXT_SIZE.
 *
 * @return enum datetime_status
 *   DATETIME_OK; DATETIME_NO_SUCH_TIME when a number is outside of the limits that struct datetime
 *   names; or DATETIME_BAD_ARGUMENT, also when size is smaller than DATETIME_TEXT_SIZE.
 */
enum datetime_status datetime_format(const struct datetime *datetime, char *text_out, size_t size);

#endif // DATETIME_H
