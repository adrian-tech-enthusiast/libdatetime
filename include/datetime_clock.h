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
 * @brief The time now as a text.
 *
 * It stands alone, because the rest of the library asks no clock: there, the same call always gives
 * the same result.
 *
 * Several threads can ask for the time at once.
 */

#ifndef DATETIME_CLOCK_H
#define DATETIME_CLOCK_H

#include <stddef.h>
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

#endif // DATETIME_CLOCK_H
