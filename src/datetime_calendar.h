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
 * @file datetime_calendar.h
 * @brief Which days and times there are. Only the library itself sees it.
 */

#ifndef DATETIME_CALENDAR_H
#define DATETIME_CALENDAR_H

#include <stdbool.h>
#include "../include/datetime.h"

/**
 * February, whose length depends on the year, and the month behind it.
 */
#define FEBRUARY 2
#define MARCH 3

/**
 * The last month, which is also the number of months in a year.
 */
#define LAST_MONTH 12

/**
 * Tell whether a date and time exists.
 *
 * @param const struct datetime *datetime
 *   The date and time, with any numbers.
 *
 * @return bool
 *   true when there is such a day and such a time.
 */
bool datetime_internal_is_real(const struct datetime *datetime);

#endif // DATETIME_CALENDAR_H
