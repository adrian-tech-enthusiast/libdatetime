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
 * @file test_dates.c
 * @brief What several tests need to compare dates.
 */

#include <stdbool.h>
#include "test_dates.h"

/** {@inheritdoc} */
bool is_same_date(const struct datetime *first, const struct datetime *second) {
  bool is_same_day = first->year == second->year && first->month == second->month && first->day == second->day;
  bool is_same_time = first->hour == second->hour && first->minute == second->minute;
  return is_same_day && is_same_time;
}

/** {@inheritdoc} */
bool is_no_date(const struct datetime *result) {
  const struct datetime nothing = {0};
  return is_same_date(result, &nothing);
}
