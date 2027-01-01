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
 * @file datetime_clock.h
 * @brief The time now as a text, and a stopwatch.
 *
 * It stands alone, because the rest of the library asks no clock: there, the same call always gives
 * the same result.
 *
 * Both clocks can be read by several threads at the same time. The stopwatch needs a system with
 * POSIX, such as Linux, macOS or a BSD: C11 has only the clock that somebody can set.
 */

#ifndef DATETIME_CLOCK_H
#define DATETIME_CLOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "datetime_status_codes.h"

/**
 * The bytes of a text written by datetime_write_now(): its 19 characters and a zero byte at its
 * end.
 */
#define DATETIME_NOW_SIZE 20

/**
 * Write the time now, in UTC and with seconds, such as "2026-12-31 14:30:05": for the lines of a
 * log.
 *
 * UTC has no summer time, so two lines of a log are never in the wrong order for that reason. They
 * can be when somebody sets the clock of the computer.
 *
 * datetime_parse() doesn't read this text: it has seconds, and a space in place of the "T".
 *
 * @param char *text_out
 *   Receives the text, on success only.
 * @param size_t size
 *   The number of bytes of room in text_out: at least DATETIME_NOW_SIZE.
 *
 * @return enum datetime_status
 *   DATETIME_OK, or why nothing is written: DATETIME_BAD_ARGUMENT, DATETIME_READ_FAILED, or
 *   DATETIME_TOO_LARGE when the clock is set to a year after 9999.
 */
enum datetime_status datetime_write_now(char *text_out, size_t size);

/**
 * A stopwatch. Only the two functions below read and write its fields. It needs no memory, and a
 * copy goes on by itself.
 */
struct datetime_stopwatch {

  /**
   * The whole seconds of the clock at the start.
   *
   * @var int64_t start_seconds.
   */
  int64_t start_seconds;

  /**
   * The nanoseconds behind them, below 1,000,000,000.
   *
   * @var int64_t start_nanoseconds.
   */
  int64_t start_nanoseconds;

  /**
   * True when the clock was read at the start.
   *
   * @var bool is_started.
   */
  bool is_started;
};

/**
 * Start a stopwatch.
 *
 *   struct datetime_stopwatch stopwatch = datetime_start_stopwatch();
 *   ...
 *   double seconds = datetime_elapsed_seconds(&stopwatch);
 *
 * It reads a clock that nobody can set, so a change of the computer's time in between changes
 * nothing. Most systems stop it while the computer sleeps.
 *
 * @return struct datetime_stopwatch
 *   The stopwatch. When the system has no such clock, it isn't started, and
 *   datetime_elapsed_seconds() gives NaN.
 */
struct datetime_stopwatch datetime_start_stopwatch(void);

/**
 * Give the seconds since a stopwatch was started. It goes on, so a program can ask again.
 *
 * @param const struct datetime_stopwatch *stopwatch
 *   The stopwatch.
 *
 * @return double
 *   The seconds with their fraction, at least 0. NaN for NULL, for a stopwatch that nobody has
 *   started, and when the clock can't be read.
 */
double datetime_elapsed_seconds(const struct datetime_stopwatch *stopwatch);

#endif // DATETIME_CLOCK_H
