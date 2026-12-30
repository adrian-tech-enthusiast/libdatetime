/**
 * @file datetime_calendar.h
 * @brief Which days and times there are. Only the library itself sees it.
 *
 * Copyright 2026 Adrián Morelos
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef DATETIME_CALENDAR_H
#define DATETIME_CALENDAR_H

#include "../include/datetime.h"

/**
 * February, whose length depends on the year, and the month behind it.
 */
#define FEBRUARY 2
#define MARCH 3

/**
 * The last month, which is also the number of months in a year.
 */
#define LAST_MONTH 12

/**
 * Tell whether a date and time exists.
 *
 * @param const struct datetime *datetime
 *   The date and time, with any numbers.
 *
 * @return int
 *   1 when there is such a day and such a time; otherwise 0.
 */
int datetime_internal_is_real(const struct datetime *datetime);

#endif // DATETIME_CALENDAR_H
