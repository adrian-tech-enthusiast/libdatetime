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

#include "test_dates.h"

/** {@inheritdoc} */
int is_same_date(const struct datetime *first, const struct datetime *second) {
  int is_same_day = first->year == second->year && first->month == second->month && first->day == second->day;
  int is_same_time = first->hour == second->hour && first->minute == second->minute;
  return is_same_day != 0 && is_same_time != 0;
}

/** {@inheritdoc} */
int is_untouched_date(const struct datetime *result) {
  const struct datetime untouched = UNTOUCHED_DATE;
  return is_same_date(result, &untouched);
}
