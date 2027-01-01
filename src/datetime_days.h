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
 * @file datetime_days.h
 * @brief Minutes since 1970-01-01T00:00 as a date and time. Only the library itself sees it.
 */

#ifndef DATETIME_DAYS_H
#define DATETIME_DAYS_H

#include <stdbool.h>
#include <stdint.h>
#include "../include/datetime.h"

/**
 * Turn minutes into a date and time.
 *
 * @param int64_t minutes
 *   The minutes since 1970-01-01T00:00: any number.
 * @param struct datetime *datetime_out
 *   Receives the date and time; its month is 0 when there is none.
 *
 * @return bool
 *   true when the minute is one of the years 0000 to 9999.
 */
bool datetime_internal_from_minutes(int64_t minutes, struct datetime *datetime_out);

#endif // DATETIME_DAYS_H
