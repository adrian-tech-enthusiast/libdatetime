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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stddef.h>
#include <stdlib.h>
#include <test.h>
#include "../include/datetime_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_test {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum datetime_status status.
   */
  enum datetime_status status;

  /**
   * Its sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers right before and behind them, which are none.
 */
static const struct status_test status_tests[] = {
  {"the sentence for DATETIME_OK", DATETIME_OK, "It worked."},
  {"the sentence for DATETIME_BAD_ARGUMENT", DATETIME_BAD_ARGUMENT, "The call is wrong: a pointer is NULL, or there is too little room for the text."},
  {"the sentence for DATETIME_WRONG_FORM", DATETIME_WRONG_FORM, "The text isn't a date and time of the form YYYY-MM-DDThh:mm."},
  {"the sentence for DATETIME_NO_SUCH_TIME", DATETIME_NO_SUCH_TIME, "There is no such day or no such time."},
  {"the sentence for DATETIME_NOT_FINITE", DATETIME_NOT_FINITE, "The number of days is NaN or infinite."},
  {"the sentence for DATETIME_TOO_LARGE", DATETIME_TOO_LARGE, "The date is before the year 0000 or after the year 9999."},
  {"the sentence for DATETIME_READ_FAILED", DATETIME_READ_FAILED, "The computer's clock can't be read."},
  {"the sentence for the number behind them", (enum datetime_status)(DATETIME_READ_FAILED + 1), "This number is no status of libdatetime."},
  {"the sentence for the number before them", (enum datetime_status)-1, "This number is no status of libdatetime."},
};

/** {@inheritdoc} */
int run_status_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(status_tests) / sizeof(status_tests[0]); i++) {
    const char *text = datetime_status_text(status_tests[i].status);
    failure_count += unit_test_text(status_tests[i].name, text, status_tests[i].expected);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
