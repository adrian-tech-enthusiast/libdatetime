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
 * @file main.c
 * @brief The unit tests of libdatetime.
 */

#include <stddef.h>
#include <test.h>
#include "calendar_unit_tests.h"
#include "clock_unit_tests.h"
#include "damaged_text_unit_tests.h"
#include "days_unit_tests.h"
#include "minutes_unit_tests.h"
#include "refusal_unit_tests.h"
#include "status_unit_tests.h"
#include "text_unit_tests.h"

/**
 * Run every group. A group that leaves an open file fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"a date and its text", run_text_unit_tests, NULL},
    {"a date and its days", run_days_unit_tests, NULL},
    {"whole minutes", run_minutes_unit_tests, NULL},
    {"every day of 10,000 years", run_calendar_unit_tests, NULL},
    {"what the functions refuse", run_refusal_unit_tests, NULL},
    {"damaged texts", run_damaged_text_unit_tests, NULL},
    {"the sentences for the statuses", run_status_unit_tests, NULL},
    {"the time now, and the stopwatch", run_clock_unit_tests, NULL},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
