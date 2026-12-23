#ifndef CALENDAR_H
#define CALENDAR_H

/**
 * The first and the last year of the checks that go through every day.
 */
#define FIRST_YEAR 1896
#define LAST_YEAR 2104

/**
 * Count the days of a month between 1896 and 2104, for the tests: not in the way that
 * the library does it.
 *
 * @param int year
 *   The year.
 * @param int month
 *   The month, from 1 to 12.
 *
 * @return int
 *   The number of days.
 */
int count_days_of_month(int year, int month);

#endif // CALENDAR_H
