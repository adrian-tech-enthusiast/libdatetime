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
 * @file datetime_logger.h
 * @brief The time now for the lines of a log, as one function.
 *
 * liblogger reads no clock. It asks for a function that writes the time and gives a yes or no, and
 * datetime_write_now() gives a status. This header stands between the two, so that no program has
 * to. It includes nothing of liblogger, and a program that has another logger can use it too:
 *
 *   logger_set_time(datetime_write_log_time);
 *
 * @see https://github.com/adrian-tech-enthusiast/liblogger
 */

#ifndef DATETIME_LOGGER_H
#define DATETIME_LOGGER_H

#include <stdbool.h>
#include <stddef.h>
#include "datetime_clock.h"
#include "datetime_status_codes.h"

/**
 * Write the time now as datetime_write_now() does, and say whether it is there.
 *
 * Several threads can call it at the same time.
 *
 * @param char *text_out
 *   Receives the text, such as "2026-12-31 14:30:05", on success only.
 * @param size_t size
 *   The number of bytes of room in text_out: at least DATETIME_NOW_SIZE.
 *
 * @return bool
 *   true when the text is there; otherwise false, for each reason that datetime_write_now() has.
 */
static inline bool datetime_write_log_time(char *text_out, size_t size) {
  return datetime_write_now(text_out, size) == DATETIME_OK;
}

#endif // DATETIME_LOGGER_H
