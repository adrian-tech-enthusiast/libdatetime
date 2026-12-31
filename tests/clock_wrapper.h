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
 * @file clock_wrapper.h
 * @brief Set the clock of the system for a test, or let it fail.
 */

#ifndef CLOCK_WRAPPER_H
#define CLOCK_WRAPPER_H

#include <stdbool.h>
#include <time.h>

/**
 * What the clock says to the library.
 */
struct clock_plan {

  /**
   * True when the plan is followed. Otherwise the clock of the system is asked.
   *
   * @var bool is_planned.
   */
  bool is_planned;

  /**
   * True when no clock can be read.
   *
   * @var bool is_broken.
   */
  bool is_broken;

  /**
   * The time.
   *
   * @var struct timespec time.
   */
  struct timespec time;
};

/**
 * Tell the clock what to say from now on.
 *
 * @param const struct clock_plan *plan
 *   The plan, which is copied.
 */
void clock_wrapper_plan(const struct clock_plan *plan);

/**
 * Take the place of timespec_get(): the linker sends the library's calls here.
 *
 * @param struct timespec *now
 *   Receives the time.
 * @param int base
 *   TIME_UTC.
 *
 * @return int
 *   The base, or 0 when the clock can't be read.
 */
int __wrap_timespec_get(struct timespec *now, int base);

#endif // CLOCK_WRAPPER_H
