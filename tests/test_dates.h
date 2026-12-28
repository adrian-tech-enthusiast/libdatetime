/**
 * @file test_dates.h
 * @brief What several tests need to compare dates.
 */

#ifndef TEST_DATES_H
#define TEST_DATES_H

#include "../include/datetime.h"

/**
 * What a result holds before each call. It is no date, so a call that writes shows.
 */
#define UNTOUCHED_DATE {-1, -2, -3, -4, -5}

/**
 * Tell whether two dates and times have the same five numbers.
 *
 * @param const struct datetime *first
 *   The one.
 * @param const struct datetime *second
 *   The other.
 *
 * @return int
 *   1 when all five are the same; otherwise 0.
 */
int is_same_date(const struct datetime *first, const struct datetime *second);

/**
 * Tell whether a result is as it was before the call.
 *
 * @param const struct datetime *result
 *   The result, which was UNTOUCHED_DATE.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
int is_untouched_date(const struct datetime *result);

#endif // TEST_DATES_H
