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
 * @file clock_wrapper.c
 * @brief Set the clock of the system for a test, or let it fail.
 */

#include <time.h>
#include "clock_wrapper.h"

/**
 * Ask the system for the time, in place of the function below.
 *
 * @param struct timespec *now
 *   Receives the time.
 * @param int base
 *   TIME_UTC.
 *
 * @return int
 *   The base, or 0.
 */
int __real_timespec_get(struct timespec *now, int base);

/**
 * What the clock says now.
 */
static struct clock_plan current_plan;

/** {@inheritdoc} */
void clock_wrapper_plan(const struct clock_plan *plan) {
  current_plan = *plan;
}

/** {@inheritdoc} */
int __wrap_timespec_get(struct timespec *now, int base) {
  if (!current_plan.is_planned) {
    return __real_timespec_get(now, base);
  }
  *now = current_plan.time;
  return current_plan.is_broken ? 0 : base;
}
