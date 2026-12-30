/**
 * @file main.c
 * @brief The unit tests of libdatetime.
 *
 * Copyright 2026 Adrián Morelos
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stddef.h>
#include <test.h>
#include "calendar_unit_tests.h"
#include "damaged_text_unit_tests.h"
#include "days_unit_tests.h"
#include "refusal_unit_tests.h"
#include "text_unit_tests.h"

/**
 * Run every group. A group that leaves an open file fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"a date and its text", run_text_unit_tests},
    {"a date and its days", run_days_unit_tests},
    {"every day of 10,000 years", run_calendar_unit_tests},
    {"what the functions refuse", run_refusal_unit_tests},
    {"damaged texts", run_damaged_text_unit_tests},
  };
  return unit_test_run_groups(groups, sizeof(groups) / sizeof(groups[0]), NULL, NULL);
}
