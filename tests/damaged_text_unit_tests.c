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
 * @file damaged_text_unit_tests.c
 * @brief The tests of texts that are nearly right.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/datetime.h"
#include "damaged_text_unit_tests.h"
#include "test_dates.h"

/**
 * The function that these tests check.
 */
#define SUBJECT "datetime_parse()"

/**
 * Tell whether datetime_parse() answers rightly about one byte in one place of a right text.
 *
 * A digit in the place of another one can make a day that doesn't exist, such as one in month
 * 91. So the question is only whether the form is accepted.
 *
 * @param size_t place
 *   The place of the byte.
 * @param int byte
 *   The byte.
 *
 * @return bool
 *   true when the form is accepted for a right byte, and refused for a wrong one.
 */
static bool is_byte_judged_rightly(size_t place, int byte) {
  const char right_text[] = "1111-11-11T11:11";

  // Exactly 16 bytes: a read after them is found by the sanitizers.
  char text[TEXT_LENGTH];
  memcpy(text, right_text, TEXT_LENGTH);
  text[place] = (char)byte;
  bool has_form = (right_text[place] == '1') ? (byte >= '0' && byte <= '9') : (text[place] == right_text[place]);
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(text, TEXT_LENGTH, &result);
  bool is_accepted = (status != DATETIME_WRONG_FORM);
  return is_accepted == has_form;
}

/**
 * Put every byte into every place of a right text, one at a time.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_every_byte(void) {
  int wrong_count = 0;
  for (size_t place = 0; place < TEXT_LENGTH; place++) {
    for (int byte = 0; byte <= UCHAR_MAX; byte++) {
      if (!is_byte_judged_rightly(place, byte)) {
        printf("Byte %d in place %zu is wrong.\n", byte, place);
        wrong_count++;
      }
    }
  }
  return unit_test_report(SUBJECT, wrong_count == 0, "each of the 256 bytes in each of the 16 places");
}

/**
 * Tell whether datetime_parse() refuses the form of a text, and gives no date.
 *
 * @param const char *text
 *   The text.
 * @param size_t length
 *   The length to give to the function.
 *
 * @return bool
 *   true when it does.
 */
static bool is_form_refused(const char *text, size_t length) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(text, length, &result);
  return status == DATETIME_WRONG_FORM && is_no_date(&result);
}

/**
 * Read the first characters of a longer line, with every length up to its end.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_lengths(void) {
  const char line[] = "2026-12-23T09:05,2026-12-24T09:05";
  int wrong_count = 0;
  for (size_t length = 0; length < sizeof(line); length++) {
    if (length != TEXT_LENGTH && !is_form_refused(line, length)) {
      printf("Length %zu is wrong.\n", length);
      wrong_count++;
    }
  }
  int failure_count = unit_test_report(SUBJECT, wrong_count == 0, "only 16 characters are read");
  const struct datetime expected = {2026, 12, 23, 9, 5};
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(line, TEXT_LENGTH, &result);
  bool is_read = (status == DATETIME_OK && is_same_date(&result, &expected));
  failure_count += unit_test_report(SUBJECT, is_read, "the first 16 characters of a longer line");
  bool is_refused = is_form_refused("", 0);
  failure_count += unit_test_report(SUBJECT, is_refused, "an empty text");
  is_refused = is_form_refused(line, SIZE_MAX);
  return failure_count + unit_test_report(SUBJECT, is_refused, "the largest length");
}

/**
 * Take one damaged copy, and check what datetime_parse() does with it.
 *
 * A copy that is accepted has the same 16 bytes as the text that datetime_format() writes for
 * its date. A copy that is refused gives no date.
 *
 * @param const char *text
 *   The damaged copy, in a block of exactly length bytes, with no zero byte behind it. It may
 *   have zero bytes inside.
 * @param size_t length
 *   How many bytes the copy has.
 * @param void *context
 *   Not used: unit_test_damaged_texts() got NULL for it.
 *
 * @return int
 *   0 when the copy is taken or refused as it should be; otherwise 1.
 */
static int check_damaged_copy(const char *text, size_t length, void *context) {
  (void)context;
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(text, length, &result);
  if (status == DATETIME_WRONG_FORM || status == DATETIME_NO_SUCH_TIME) {
    return is_no_date(&result) ? 0 : 1;
  }
  char formatted[DATETIME_TEXT_SIZE] = "?";
  enum datetime_status format_status = datetime_format(&result, formatted, sizeof(formatted));
  bool is_right = (status == DATETIME_OK && format_status == DATETIME_OK && length == TEXT_LENGTH);
  return (is_right && memcmp(formatted, text, TEXT_LENGTH) == 0) ? 0 : 1;
}

/** {@inheritdoc} */
int run_damaged_text_unit_tests(void) {
  int failure_count = check_every_byte();
  failure_count += check_lengths();
  failure_count += unit_test_damaged_texts("every damaged copy of 2028-02-29T23:59", "2028-02-29T23:59", TEXT_LENGTH, check_damaged_copy, NULL);
  failure_count += unit_test_damaged_texts("every damaged copy of 0000-01-01T00:00", "0000-01-01T00:00", TEXT_LENGTH, check_damaged_copy, NULL);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
