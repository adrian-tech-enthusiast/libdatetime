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
 * @file datetime_status_codes.c
 * @brief The sentences for the answers of the library.
 */

#include "../include/datetime_status_codes.h"

/** {@inheritdoc} */
const char* datetime_status_text(enum datetime_status status) {
  switch (status) {
    case DATETIME_OK:
      return "It worked.";
    case DATETIME_BAD_ARGUMENT:
      return "The call is wrong: a pointer is NULL, or there is too little room for the text.";
    case DATETIME_WRONG_FORM:
      return "The text isn't a date and time of the form YYYY-MM-DDThh:mm.";
    case DATETIME_NO_SUCH_TIME:
      return "There is no such day or no such time.";
    case DATETIME_NOT_FINITE:
      return "The number of days is NaN or infinite.";
    case DATETIME_TOO_LARGE:
      return "The date is before the year 0000 or after the year 9999.";
    case DATETIME_READ_FAILED:
      return "The computer's clock can't be read.";
    default:
      return "This number is no status of libdatetime.";
  }
}
