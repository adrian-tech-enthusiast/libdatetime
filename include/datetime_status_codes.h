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
 * @file datetime_status_codes.h
 * @brief Everything that a call can answer, and a sentence for each answer.
 */

#ifndef DATETIME_STATUS_CODES_H
#define DATETIME_STATUS_CODES_H

/**
 * How a call ended.
 */
enum datetime_status {

  /**
   * It worked.
   */
  DATETIME_OK = 0,

  /**
   * The call is wrong: a pointer is NULL, or there is too little room for the text.
   */
  DATETIME_BAD_ARGUMENT = 1,

  /**
   * The text has another form, such as "2026-1-5".
   */
  DATETIME_WRONG_FORM = 2,

  /**
   * There is no such day or no such time, such as February 30 or 24:00. A struct datetime that
   * nobody has filled is one of them, because it has no month 0.
   */
  DATETIME_NO_SUCH_TIME = 3,

  /**
   * The number of days is NaN or infinite.
   */
  DATETIME_NOT_FINITE = 4,

  /**
   * The result is before the year 0000 or after the year 9999.
   */
  DATETIME_TOO_LARGE = 5,

  /**
   * The computer's clock can't be read.
   */
  DATETIME_READ_FAILED = 6,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum datetime_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that
 *   is no status has a sentence too, so the answer is never NULL.
 */
const char* datetime_status_text(enum datetime_status status);

#endif // DATETIME_STATUS_CODES_H
