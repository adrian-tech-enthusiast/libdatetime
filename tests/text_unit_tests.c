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
 * @file text_unit_tests.c
 * @brief The tests of a date and its text.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <test.h>
#include <test_arrays.h>
#include "../include/datetime.h"
#include "test_dates.h"
#include "text_unit_tests.h"

/**
 * One date and time, and its text.
 */
struct text_test {

  /**
   * What the test is for.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The date and time.
   *
   * @var struct datetime datetime.
   */
  struct datetime datetime;
};

/**
 * Both ends of each number, and the leap years.
 */
static const struct text_test text_tests[] = {
  {"each number is in its own place", "2026-12-23T09:05", {2026, 12, 23, 9, 5}},
  {"each number is padded with a zero", "0026-01-02T03:04", {26, 1, 2, 3, 4}},
  {"the first minute", "0000-01-01T00:00", {0, 1, 1, 0, 0}},
  {"the last minute", "9999-12-31T23:59", {9999, 12, 31, 23, 59}},
  {"the first month", "2026-01-10T10:10", {2026, 1, 10, 10, 10}},
  {"June 30", "2026-06-30T10:10", {2026, 6, 30, 10, 10}},
  {"hour 23", "2026-06-10T23:10", {2026, 6, 10, 23, 10}},
  {"minute 59", "2026-06-10T10:59", {2026, 6, 10, 10, 59}},
  {"year 0 is a leap year", "0000-02-29T00:00", {0, 2, 29, 0, 0}},
  {"2024 is a leap year", "2024-02-29T10:10", {2024, 2, 29, 10, 10}},
  {"2000 is a leap year", "2000-02-29T23:59", {2000, 2, 29, 23, 59}},
};

/**
 * Read the text of a test.
 *
 * @param const struct text_test *test
 *   The test.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_parse(const struct text_test *test) {
  struct datetime result = UNTOUCHED_DATE;
  enum datetime_status status = datetime_parse(test->text, TEXT_LENGTH, &result);
  bool is_right = (status == DATETIME_OK && is_same_date(&result, &test->datetime));
  return unit_test_report("datetime_parse()", test->name, is_right);
}

/**
 * Write the text of a test into a buffer with some room behind it.
 *
 * @param const struct text_test *test
 *   The test.
 * @param size_t size
 *   The size to give to the function, up to ROOM_SIZE.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_format(const struct text_test *test, size_t size) {
  char text[ROOM_SIZE];
  unit_test_mark_bytes(text, sizeof(text));
  enum datetime_status status = datetime_format(&test->datetime, text, size);
  bool is_right = (status == DATETIME_OK && memcmp(text, test->text, DATETIME_TEXT_SIZE) == 0);
  size_t failure_count = unit_test_report("datetime_format()", test->name, is_right);
  size_t change_count = unit_test_count_changed_bytes(text + DATETIME_TEXT_SIZE, (ROOM_SIZE - DATETIME_TEXT_SIZE) * 1);
  return failure_count + unit_test_report(test->name, "nothing is written behind the text", change_count == 0);
}

/**
 * Write a text into the memory of its date, and read a date into the memory of its text.
 *
 * @return size_t
 *   The number of checks that failed.
 */
static size_t check_shared_memory(void) {
  const struct text_test *test = &text_tests[0];

  // The five numbers of a date have more bytes than its text.
  struct datetime datetime = test->datetime;
  char *text = (char *)&datetime;
  enum datetime_status status = datetime_format(&datetime, text, sizeof(datetime));
  bool is_written = (status == DATETIME_OK && strcmp(text, test->text) == 0);
  size_t failure_count = unit_test_report("datetime_format()", "the text in the memory of the date", is_written);
  memcpy(text, test->text, DATETIME_TEXT_SIZE);
  enum datetime_status parse_status = datetime_parse(text, TEXT_LENGTH, &datetime);
  bool is_read = (parse_status == DATETIME_OK && is_same_date(&datetime, &test->datetime));
  return failure_count + unit_test_report("datetime_parse()", "the date in the memory of the text", is_read);
}

/** {@inheritdoc} */
size_t run_text_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(text_tests) / sizeof(text_tests[0]); i++) {
    failure_count += check_parse(&text_tests[i]);
    failure_count += check_format(&text_tests[i], DATETIME_TEXT_SIZE);
  }
  const struct text_test large_buffer = {"a buffer larger than DATETIME_TEXT_SIZE", "2026-12-23T09:05", {2026, 12, 23, 9, 5}};
  failure_count += check_format(&large_buffer, ROOM_SIZE);
  failure_count += check_shared_memory();
  return failure_count;
}
