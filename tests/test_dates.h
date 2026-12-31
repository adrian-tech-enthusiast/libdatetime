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
 * @file test_dates.h
 * @brief What several tests need to compare dates.
 */

#ifndef TEST_DATES_H
#define TEST_DATES_H

#include <stdbool.h>
#include "../include/datetime.h"

/**
 * The length of a text, without the zero byte at its end.
 */
#define TEXT_LENGTH 16

/**
 * The room for a text: more than DATETIME_TEXT_SIZE, so that a byte behind the text shows, and more
 * than five numbers of any int need, so that snprintf() can't cut a wrong number to a right one.
 */
#define ROOM_SIZE 80

/**
 * What a number of days holds before each call. It is before the first day, so no date gives it.
 */
#define UNTOUCHED_DAYS (-999999.0)

/**
 * What a result holds before each call. It is no date, so a call that writes shows.
 */
#define UNTOUCHED_DATE {-1, -2, -3, -4, -5}

/**
 * Tell whether two dates and times have the same five numbers.
 *
 * @param const struct datetime *first
 *   The one.
 * @param const struct datetime *second
 *   The other.
 *
 * @return bool
 *   true when all five are the same.
 */
bool is_same_date(const struct datetime *first, const struct datetime *second);

/**
 * Tell whether a result is the one of a refused call: a 0 in each place. No month is 0, so every
 * function refuses it.
 *
 * @param const struct datetime *result
 *   The result, which was UNTOUCHED_DATE.
 *
 * @return bool
 *   true when it is.
 */
bool is_no_date(const struct datetime *result);

#endif // TEST_DATES_H
