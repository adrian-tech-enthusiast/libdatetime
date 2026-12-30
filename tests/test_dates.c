/**
 * @file test_dates.c
 * @brief What several tests need to compare dates.
 *
 * Copyright 2026 Adrián Morelos
 * SPDX-License-Identifier: Apache-2.0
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
