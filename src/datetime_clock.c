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
 * @file datetime_clock.c
 * @brief The time now as a text, and a stopwatch.
 */

/**
 * C11 has only the clock that somebody can set, so the stopwatch asks for POSIX: clock_gettime().
 */
#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include "../include/datetime.h"
#include "../include/datetime_clock.h"
#include "datetime_days.h"

/**
 * The number of seconds in a minute.
 */
#define SECONDS_PER_MINUTE 60

/**
 * The number of nanoseconds in a second.
 */
#define NANOSECONDS_PER_SECOND 1e9

/**
 * Where the "T" of datetime_format() stands, and where the seconds begin behind its text.
 */
#define SPACE_PLACE 10
#define SECONDS_START (DATETIME_TEXT_SIZE - 1)

_Static_assert(SECONDS_START + sizeof(":00") == DATETIME_NOW_SIZE, "a colon and two digits stand behind the minutes");

/**
 * Write a time with seconds, such as "2026-12-31 14:30:05".
 *
 * @param int64_t seconds
 *   The seconds since 1970-01-01T00:00 in UTC. Leap seconds aren't counted, as in every clock of a
 *   computer.
 * @param char *text_out
 *   Receives the text, DATETIME_NOW_SIZE bytes, on success only.
 *
 * @return enum datetime_status
 *   DATETIME_OK, or DATETIME_TOO_LARGE outside of the years 0000 to 9999.
 */
static enum datetime_status write_seconds(int64_t seconds, char *text_out) {
  // Before 1970, the division has rounded up, and the rest is below 0.
  int64_t minutes = seconds / SECONDS_PER_MINUTE;
  int second = (int)(seconds % SECONDS_PER_MINUTE);
  if (second < 0) {
    second += SECONDS_PER_MINUTE;
    minutes--;
  }
  struct datetime datetime;
  if (!datetime_internal_from_minutes(minutes, &datetime)) {
    return DATETIME_TOO_LARGE;
  }
  enum datetime_status status = datetime_format(&datetime, text_out, DATETIME_NOW_SIZE);
  const char seconds_text[] = {':', (char)('0' + second / 10), (char)('0' + second % 10), '\0'};
  text_out[SPACE_PLACE] = ' ';
  memcpy(&text_out[SECONDS_START], seconds_text, sizeof(seconds_text));
  return status;
}

/** {@inheritdoc} */
enum datetime_status datetime_write_now(char *text_out, size_t size) {
  if (text_out == NULL || size < DATETIME_NOW_SIZE) {
    return DATETIME_BAD_ARGUMENT;
  }
  struct timespec now;
  if (timespec_get(&now, TIME_UTC) != TIME_UTC) {
    return DATETIME_READ_FAILED;
  }
  return write_seconds((int64_t)now.tv_sec, text_out);
}

/** {@inheritdoc} */
struct datetime_stopwatch datetime_start_stopwatch(void) {
  struct timespec now;
  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return (struct datetime_stopwatch){.is_started = false};
  }
  return (struct datetime_stopwatch){.start_seconds = (int64_t)now.tv_sec, .start_nanoseconds = (int64_t)now.tv_nsec, .is_started = true};
}

/** {@inheritdoc} */
double datetime_elapsed_seconds(const struct datetime_stopwatch *stopwatch) {
  if (stopwatch == NULL || !stopwatch->is_started) {
    return (double)NAN;
  }
  const struct datetime_stopwatch now = datetime_start_stopwatch();
  if (!now.is_started) {
    return (double)NAN;
  }
  int64_t seconds = now.start_seconds - stopwatch->start_seconds;
  int64_t nanoseconds = now.start_nanoseconds - stopwatch->start_nanoseconds;
  return (double)seconds + (double)nanoseconds / NANOSECONDS_PER_SECOND;
}
