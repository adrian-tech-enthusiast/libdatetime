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
 * @brief Set the clocks of the system for a test, or let them fail.
 */

#ifndef CLOCK_WRAPPER_H
#define CLOCK_WRAPPER_H

#include <stdbool.h>
#include <sys/types.h>
#include <time.h>

/**
 * What the clocks say to the library.
 */
struct clock_plan {

  /**
   * True when the plan is followed. Otherwise the clocks of the system are asked.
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
 * Tell the clocks what to say from now on.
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

/**
 * Take the place of clock_gettime(): the linker sends the library's calls here.
 *
 * @param clockid_t clock
 *   Which clock.
 * @param struct timespec *now
 *   Receives the time.
 *
 * @return int
 *   0, or -1 when the clock can't be read. A plan has only the clock that nobody can set.
 */
int __wrap_clock_gettime(clockid_t clock, struct timespec *now);

#endif // CLOCK_WRAPPER_H
